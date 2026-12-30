#include <stdbool.h>
#include <stdint.h>
#include "console.h"
#include "io.h"
#include "idt.h"

#define KEY_QUEUE_SIZE 32
static volatile uint8_t key_queue[KEY_QUEUE_SIZE];
static volatile uint8_t queue_read, queue_write;

static void keyboard_irq(void) {
    uint8_t next = (uint8_t)((queue_write + 1) % KEY_QUEUE_SIZE);
    uint8_t scancode = inb(0x60);
    if (next != queue_read) {
        key_queue[queue_write] = scancode;
        queue_write = next;
    }
}

static const char normal_map[128] = {
    0,0,'1','2','3','4','5','6','7','8','9','0','-','=', '\b','\t',
    'q','w','e','r','t','y','u','i','o','p','[',']','\n',0,'a','s',
    'd','f','g','h','j','k','l',';','\'','\x60',0,'\\','z','x','c','v',
    'b','n','m',',','.','/',0,'*',0,' '
};
static const char shifted_map[128] = {
    0,0,'!','@','#','$','%','^','&','*','(',')','_','+', '\b','\t',
    'Q','W','E','R','T','Y','U','I','O','P','{','}','\n',0,'A','S',
    'D','F','G','H','J','K','L',':','"','~',0,'|','Z','X','C','V',
    'B','N','M','<','>','?',0,'*',0,' '
};
static bool left_shift, right_shift, caps_lock, extended;

static bool shift_is_down(void) { return left_shift || right_shift; }
static char translate(uint8_t scancode) {
    char base = normal_map[scancode];
    if (base >= 'a' && base <= 'z')
        return shift_is_down() != caps_lock ? shifted_map[scancode] : base;
    return shift_is_down() ? shifted_map[scancode] : base;
}
static void handle_extended(uint8_t scancode) {
    switch (scancode) {
    case 0x48: console_move_cursor_up(); break;
    case 0x50: console_move_cursor_down(); break;
    case 0x4B: console_move_cursor_left(); break;
    case 0x4D: console_move_cursor_right(); break;
    }
}

static char read_char(void) {
    if (queue_read == queue_write) return 0;
    uint8_t scancode = key_queue[queue_read];
    queue_read = (uint8_t)((queue_read + 1) % KEY_QUEUE_SIZE);
    if (scancode == 0xE0) { extended = true; return 0; }

    bool released = scancode & 0x80;
    uint8_t key = scancode & 0x7F;
    if (released) {
        if (!extended && key == 0x2A) left_shift = false;
        if (!extended && key == 0x36) right_shift = false;
        extended = false;
        return 0;
    }

    char character = 0;
    if (!extended && scancode == 0x2A) left_shift = true;
    else if (!extended && scancode == 0x36) right_shift = true;
    else if (!extended && scancode == 0x3A) caps_lock = !caps_lock;
    else if (extended) handle_extended(scancode);
    else if (scancode < sizeof(normal_map)) character = translate(scancode);

    extended = false;   
    return character;
}

void keyboard_init(void) {
    left_shift = right_shift = caps_lock = extended = false;
    queue_read = queue_write = 0;
    irq_register_handler(1, keyboard_irq);
    irq_unmask(1);
    __asm__ volatile ("sti");
}

void keyboard_handle_input(void) {
    char c = read_char();
    if (c) console_putchar(c);
}

char keyboard_getchar(void) {
    char c;
    while (!(c = read_char())) { }
    return c;
}
