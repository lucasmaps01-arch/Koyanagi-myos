#ifndef IDT_H
#define IDT_H
#include <stdint.h>
typedef void (*irq_handler_t)(void);
void idt_init(void);
void irq_register_handler(uint8_t irq, irq_handler_t handler);
void irq_unmask(uint8_t irq);
#endif
