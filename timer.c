#include <stdint.h>
#include "idt.h"
#include "io.h"
#include "timer.h"

#define PIT_INPUT_HZ 1193182u
#define PIT_DEFAULT_HZ 100u

static volatile uint32_t ticks;
static uint32_t pit_frequency = PIT_DEFAULT_HZ;

static void timer_irq(void) {
    ++ticks;
}

void timer_init(uint32_t frequency_hz) {
    if (frequency_hz == 0) frequency_hz = PIT_DEFAULT_HZ;
    uint32_t divisor = PIT_INPUT_HZ / frequency_hz;
    if (divisor == 0) divisor = 1;
    if (divisor > 0xFFFF) divisor = 0xFFFF;
    pit_frequency = PIT_INPUT_HZ / divisor;
    ticks = 0;

    irq_register_handler(0, timer_irq);
    outb(0x43, 0x36); /* channel 0, low/high byte, square wave */
    outb(0x40, (uint8_t)(divisor & 0xFF));
    outb(0x40, (uint8_t)(divisor >> 8));
    irq_unmask(0);
}

uint32_t timer_uptime_seconds(void) {
    return ticks / pit_frequency;
}

uint32_t timer_ticks(void) { return ticks; }

void timer_sleep_ms(uint32_t milliseconds) {
    uint32_t whole_seconds = milliseconds / 1000;
    uint32_t remainder_ms = milliseconds % 1000;
    uint32_t fractional_ticks = (remainder_ms * pit_frequency + 999) / 1000;
    uint32_t delay_ticks;
    if (whole_seconds > (0x7FFFFFFFu - fractional_ticks) / pit_frequency)
        delay_ticks = 0x7FFFFFFFu;
    else
        delay_ticks = whole_seconds * pit_frequency + fractional_ticks;
    if (delay_ticks == 0 && milliseconds != 0) delay_ticks = 1;
    uint32_t deadline = ticks + delay_ticks;
    while ((int32_t)(ticks - deadline) < 0)
        __asm__ volatile ("sti; hlt" ::: "memory");
}
