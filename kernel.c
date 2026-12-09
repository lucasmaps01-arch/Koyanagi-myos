#include <stdint.h>
#include <stddef.h>

#define VGA_WIDTH 80
#define VGA_HEIGHT 25

static volatile uint16_t *const vga = (uint16_t *)0xB8000;

static void clear_screen(void) {
    for (size_t i = 0; i < VGA_WIDTH * VGA_HEIGHT; i++)
        vga[i] = (uint16_t)' ' | (0x07 << 8);
}

static void print_at(size_t row, size_t col, const char *s, uint8_t color) {
    for (size_t i = 0; s[i]; i++)
        vga[row * VGA_WIDTH + col + i] = (uint16_t)s[i] | ((uint16_t)color << 8);
}

void kernel_main(void) {
    clear_screen();
    print_at(0, 0, "Hello from my own OS!", 0x0A);
    print_at(2, 0, "Kernel running. Nothing else to do yet.", 0x07);
}
