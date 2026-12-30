#include <stdint.h>
#include "graphics.h"
#include "idt.h"
#include "io.h"
#include "mouse.h"

static volatile uint32_t pointer_x, pointer_y;
static volatile uint8_t packet[3];
static volatile uint8_t packet_index, buttons;
static volatile uint8_t click_pending;
static int ready;

static uint32_t disable_interrupts(void) {
    uint32_t flags;
    __asm__ volatile ("pushfl; popl %0; cli" : "=r"(flags) :: "memory");
    return flags;
}

static void restore_interrupts(uint32_t flags) {
    if (flags & (1u << 9)) __asm__ volatile ("sti" ::: "memory");
}

static int wait_input_clear(void) {
    for (uint32_t i = 0; i < 100000; ++i)
        if (!(inb(0x64) & 0x02)) return 1;
    return 0;
}

static int wait_output_full(void) {
    for (uint32_t i = 0; i < 100000; ++i)
        if (inb(0x64) & 0x01) return 1;
    return 0;
}

static int send_mouse_command(uint8_t command) {
    if (!wait_input_clear()) return 0;
    outb(0x64, 0xD4);
    if (!wait_input_clear()) return 0;
    outb(0x60, command);
    if (!wait_output_full()) return 0;
    return inb(0x60) == 0xFA;
}

static uint32_t clamp_position(int32_t value, uint32_t max) {
    if (value < 0) return 0;
    if ((uint32_t)value > max) return max;
    return (uint32_t)value;
}

static void mouse_irq(void) {
    uint8_t byte = inb(0x60);
    if (packet_index == 0 && !(byte & 0x08)) return;
    packet[packet_index++] = byte;
    if (packet_index < 3) return;
    packet_index = 0;
    if (packet[0] & 0xC0) return;

    int32_t dx = (int8_t)packet[1];
    int32_t dy = -(int8_t)packet[2];
    pointer_x = clamp_position((int32_t)pointer_x + dx, graphics_width() - 1);
    pointer_y = clamp_position((int32_t)pointer_y + dy, graphics_height() - 1);

    uint8_t new_buttons = packet[0] & 0x07;
    if ((new_buttons & 1) && !(buttons & 1)) click_pending = 1;
    buttons = new_buttons;
}

int mouse_init(void) {
    if (!graphics_is_available()) return 0;
    uint32_t flags = disable_interrupts();
    pointer_x = graphics_width() / 2;
    pointer_y = graphics_height() / 2;
    packet_index = buttons = click_pending = 0;

    if (!wait_input_clear()) goto failed;
    outb(0x64, 0xA8); /* enable auxiliary PS/2 port */
    if (!wait_input_clear()) goto failed;
    outb(0x64, 0x20); /* read controller command byte */
    if (!wait_output_full()) goto failed;
    uint8_t command_byte = inb(0x60);
    command_byte |= 0x02;  /* enable IRQ12 */
    command_byte &= (uint8_t)~0x20; /* enable auxiliary clock */
    if (!wait_input_clear()) goto failed;
    outb(0x64, 0x60);
    if (!wait_input_clear()) goto failed;
    outb(0x60, command_byte);

    if (!send_mouse_command(0xF6) || !send_mouse_command(0xF4)) goto failed;
    irq_register_handler(12, mouse_irq);
    irq_unmask(12);
    ready = 1;
    restore_interrupts(flags);
    return 1;

failed:
    restore_interrupts(flags);
    return 0;
}

uint32_t mouse_x(void) { return pointer_x; }
uint32_t mouse_y(void) { return pointer_y; }

int mouse_poll_click(uint32_t *x, uint32_t *y) {
    if (!ready || !click_pending) return 0;
    click_pending = 0;
    if (x) *x = pointer_x;
    if (y) *y = pointer_y;
    return 1;
}
