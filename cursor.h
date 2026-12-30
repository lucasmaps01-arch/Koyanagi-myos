#ifndef CURSOR_H
#define CURSOR_H

#include <stdint.h>

void cursor_init(uint32_t x, uint32_t y);
void cursor_show(void);
void cursor_hide(void);
void cursor_move(uint32_t x, uint32_t y);
uint32_t cursor_x(void);
uint32_t cursor_y(void);

#endif
