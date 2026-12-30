#include <stdint.h>
#include "idt.h"
#include "io.h"
#include "kprintf.h"
struct idt_entry { uint16_t low, selector; uint8_t zero, flags; uint16_t high; } __attribute__((packed));
struct idt_pointer { uint16_t limit; uint32_t base; } __attribute__((packed));
static struct idt_entry idt[256];
static struct idt_pointer idt_ptr;
static irq_handler_t irq_handlers[16];
extern void idt_load(uint32_t);
extern void *isr_stub_table[32];
extern void *irq_stub_table[16];
static void set_gate(uint8_t v, uint32_t h) {
    idt[v].low = h & 0xFFFF; idt[v].selector = 0x08; idt[v].zero = 0;
    idt[v].flags = 0x8E; idt[v].high = h >> 16;
}
void irq_register_handler(uint8_t irq, irq_handler_t handler) { if (irq < 16) irq_handlers[irq] = handler; }
void idt_dispatch(uint32_t vector, uint32_t error_code) {
    if (vector < 32) {
        kprintf("\nEXCEPTION %u (error 0x%x)\n", vector, error_code);
        for (;;) __asm__ volatile ("cli; hlt");
    }
    if (vector < 48) {
        uint8_t irq = vector - 32;
        if (irq_handlers[irq]) irq_handlers[irq]();
        if (irq >= 8) outb(0xA0, 0x20);
        outb(0x20, 0x20);
    }
}
void idt_init(void) {
    for (uint32_t i = 0; i < 256; ++i) {
        idt[i].low = 0; idt[i].selector = 0; idt[i].zero = 0;
        idt[i].flags = 0; idt[i].high = 0;
    }
    for (uint32_t i = 0; i < 32; ++i) set_gate((uint8_t)i, (uint32_t)isr_stub_table[i]);
    outb(0x20, 0x11); outb(0xA0, 0x11);
    outb(0x21, 0x20); outb(0xA1, 0x28);
    outb(0x21, 0x04); outb(0xA1, 0x02);
    outb(0x21, 0x01); outb(0xA1, 0x01);
    for (uint32_t i = 0; i < 16; ++i) set_gate((uint8_t)(32 + i), (uint32_t)irq_stub_table[i]);
    outb(0x21, 0xFF); outb(0xA1, 0xFF);
    idt_ptr.limit = sizeof(idt) - 1; idt_ptr.base = (uint32_t)&idt;
    idt_load((uint32_t)&idt_ptr);
}
void irq_unmask(uint8_t irq) {
    uint16_t port = irq < 8 ? 0x21 : 0xA1;
    uint8_t line = irq < 8 ? irq : irq - 8;
    outb(port, inb(port) & (uint8_t)~(1u << line));
    if (irq >= 8) outb(0x21, inb(0x21) & (uint8_t)~(1u << 2));
}
