#include <stdbool.h>
#include <stdint.h>
#include "console.h"
#include "io.h"

static uint16_t vga_entry(char character, uint8_t color) { return (uint16_t)character | ((uint16_t)color << 8); }

void scroll_screen(volatile uint16_t *buffer, uint8_t color) {
    // Move rows 1..24 up to rows 0..23
    for (int row = 1; row < VGA_HEIGHT; row++) {
        for (int col = 0; col < VGA_WIDTH; col++) {
            buffer[(row - 1) * VGA_WIDTH + col] = buffer[row * VGA_WIDTH + col];
        }
    }

    // Clear bottom row
    uint16_t blank = vga_entry(' ', color);
    for (int col = 0; col < VGA_WIDTH; col++) {
        buffer[(VGA_HEIGHT - 1) * VGA_WIDTH + col] = blank;
    }
}
