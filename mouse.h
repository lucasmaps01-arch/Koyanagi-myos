#ifndef MOUSE_H
#define MOUSE_H

#include <stdint.h>

int mouse_init(void);
uint32_t mouse_x(void);
uint32_t mouse_y(void);
int mouse_poll_click(uint32_t *x, uint32_t *y);

#endif
