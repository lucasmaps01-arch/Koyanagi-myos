#ifndef GRAPHICS_H
#define GRAPHICS_H

#include <stdint.h>

int graphics_init(uint32_t multiboot_info_address);
int graphics_is_available(void);
uint32_t graphics_width(void);
uint32_t graphics_height(void);
void graphics_clear(uint32_t rgb);
void graphics_fill_rect(uint32_t x, uint32_t y, uint32_t width,
                        uint32_t height, uint32_t rgb);
void graphics_draw_char(uint32_t x, uint32_t y, char c,
                        uint32_t foreground, uint32_t background);
void graphics_draw_text(uint32_t x, uint32_t y, const char *text,
                        uint32_t rgb);
void graphics_draw_rgb_image(uint32_t x, uint32_t y, uint32_t width,
                             uint32_t height, const uint32_t *pixels);
void graphics_scroll_text_up(uint32_t pixel_rows, uint32_t background);
uint32_t graphics_vga_color(uint8_t color);

#endif
