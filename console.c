#include "console.h"
#include "io.h"
#include "scrolling.h"
#include "graphics.h"

static volatile uint16_t *const vga = (uint16_t *)0xB8000;
static size_t cursor_row, cursor_col;
static const uint8_t text_color = 0x07;

static void update_cursor(void) {
    uint16_t position = cursor_row * VGA_WIDTH + cursor_col;
    outb(0x3D4, 0x0F); outb(0x3D5, position & 0xFF);
    outb(0x3D4, 0x0E); outb(0x3D5, (position >> 8) & 0xFF);
}
static void newline(void) {
    cursor_col = 0;
    if (cursor_row == VGA_HEIGHT - 1) {
        if (graphics_is_available()) graphics_scroll_text_up(12, 0x000000);
        else scroll_screen(vga, text_color);
    } else {
        ++cursor_row;
    }
}
void console_init(void) {
    if (graphics_is_available()) graphics_clear(0x000000);
    else for (size_t i = 0; i < VGA_WIDTH * VGA_HEIGHT; ++i)
        vga[i] = (uint16_t)' ' | ((uint16_t)text_color << 8);
    cursor_row = cursor_col = 0;
    update_cursor();
}
void console_write_at(size_t row, size_t col, const char *text, uint8_t color) {
    if (row >= VGA_HEIGHT) return;
    if (graphics_is_available()) {
        uint32_t x = (uint32_t)col * 8;
        uint32_t y = (uint32_t)row * 12;
        graphics_draw_text(x, y, text, graphics_vga_color(color));
        return;
    }
    for (size_t i = 0; text[i] && col + i < VGA_WIDTH; ++i)
        vga[row * VGA_WIDTH + col + i] = (uint16_t)text[i] | ((uint16_t)color << 8);
}
void console_set_cursor(size_t row, size_t col) {
    cursor_row = row % VGA_HEIGHT; cursor_col = col % VGA_WIDTH; update_cursor();
}
void console_putchar(char character) {
    if (character == '\n') newline();
    else if (character == '\b') {
        console_move_cursor_left();
        if (graphics_is_available())
            graphics_draw_char((uint32_t)cursor_col * 8, (uint32_t)cursor_row * 12,
                               ' ', graphics_vga_color(text_color), 0x000000);
        else vga[cursor_row * VGA_WIDTH + cursor_col] = (uint16_t)' ' | ((uint16_t)text_color << 8);
    } else if (character == '\t') {
        do { console_putchar(' '); } while (cursor_col % 4 != 0);
    } else {
        if (graphics_is_available())
            graphics_draw_char((uint32_t)cursor_col * 8, (uint32_t)cursor_row * 12,
                               character, graphics_vga_color(text_color), 0x000000);
        else vga[cursor_row * VGA_WIDTH + cursor_col] = (uint16_t)character | ((uint16_t)text_color << 8);
        if (++cursor_col == VGA_WIDTH) newline();
    }
    update_cursor();
}
void console_move_cursor_up(void) {
    cursor_row = cursor_row ? cursor_row - 1 : VGA_HEIGHT - 1; update_cursor();
}
void console_move_cursor_down(void) {
    cursor_row = (cursor_row + 1) % VGA_HEIGHT; update_cursor();
}
void console_move_cursor_left(void) {
    if (cursor_col) --cursor_col;
    else { cursor_col = VGA_WIDTH - 1; cursor_row = cursor_row ? cursor_row - 1 : VGA_HEIGHT - 1; }
    update_cursor();
}
void console_move_cursor_right(void) {
    if (++cursor_col == VGA_WIDTH) newline();
    update_cursor();
}
