#include <stdint.h>
#include "gdt.h"

struct gdt_entry {
    uint16_t limit_low;
    uint16_t base_low;
    uint8_t  base_mid;
    uint8_t  access;
    uint8_t  granularity;   /* high nibble: flags, low nibble: limit 19:16 */
    uint8_t  base_high;
} __attribute__((packed));

struct gdt_ptr {
    uint16_t limit;         /* size of table - 1 */
    uint32_t base;          /* linear address of table */
} __attribute__((packed));

#define GDT_ENTRIES 3

static struct gdt_entry gdt[GDT_ENTRIES];
static struct gdt_ptr   gdt_pointer;

extern void gdt_flush(uint32_t gdt_ptr_addr);   /* gdt_flush.asm */

static void gdt_set(int i, uint32_t base, uint32_t limit,
                    uint8_t access, uint8_t flags) {
    gdt[i].base_low    = base & 0xFFFF;
    gdt[i].base_mid    = (base >> 16) & 0xFF;
    gdt[i].base_high   = (base >> 24) & 0xFF;
    gdt[i].limit_low   = limit & 0xFFFF;
    gdt[i].granularity = ((limit >> 16) & 0x0F) | (flags & 0xF0);
    gdt[i].access      = access;
}

void gdt_init(void) {
    gdt_pointer.limit = sizeof(gdt) - 1;
    gdt_pointer.base  = (uint32_t)&gdt;

    gdt_set(0, 0, 0,       0x00, 0x00);   /* null descriptor */
    gdt_set(1, 0, 0xFFFFF, 0x9A, 0xC0);   /* kernel code: ring 0, exec/read, 4K pages, 32-bit */
    gdt_set(2, 0, 0xFFFFF, 0x92, 0xC0);   /* kernel data: ring 0, read/write */

    gdt_flush((uint32_t)&gdt_pointer);
}