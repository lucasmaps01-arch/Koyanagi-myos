#ifndef CONSOLE_H
#define CONSOLE_H
#include <stddef.h>
#include <stdint.h>
#define VGA_WIDTH 80
#define VGA_HEIGHT 25
void console_init(void);
void console_write_at(size_t row, size_t col, const char *text, uint8_t color);
void console_putchar(char character);
void console_move_cursor_up(void);
void console_move_cursor_down(void);
void console_move_cursor_left(void);
void console_move_cursor_right(void);
void console_set_cursor(size_t row, size_t col);
#endif
