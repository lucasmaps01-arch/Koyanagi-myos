#ifndef SCROLLING_H
#define SCROLLING_H

#include <stdint.h>

void scroll_screen(volatile uint16_t *buffer, uint8_t color);

#endif // SCROLLING_H