#include <stdint.h>

#define COM1 0x3F8

static inline void outb(uint16_t port, uint8_t val) {
    __asm__ volatile ("outb %0, %1" : : "a"(val), "Nd"(port));
}
static inline uint8_t inb(uint16_t port) {
    uint8_t r;
    __asm__ volatile ("inb %1, %0" : "=a"(r) : "Nd"(port));
    return r;
}

void serial_init(void) {
    outb(COM1 + 1, 0x00);  // disable interrupts
    outb(COM1 + 3, 0x80);  // enable DLAB (set baud divisor)
    outb(COM1 + 0, 0x03);  // divisor 3 -> 38400 baud
    outb(COM1 + 1, 0x00);
    outb(COM1 + 3, 0x03);  // 8 bits, no parity, 1 stop bit
    outb(COM1 + 2, 0xC7);  // enable FIFO
    outb(COM1 + 4, 0x0B);  // RTS/DSR set
}

void serial_putc(char c) {
    while (!(inb(COM1 + 5) & 0x20));  // wait until transmit buffer empty
    outb(COM1, c);
}

void serial_write(const char *s) {
    for (; *s; s++) {
        if (*s == '\n') serial_putc('\r');
        serial_putc(*s);
    }
}