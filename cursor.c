#include <stdint.h>
#include "cursor.h"
#include "graphics.h"

#define CURSOR_WIDTH 16
#define CURSOR_HEIGHT 20

static const char shape[CURSOR_HEIGHT][CURSOR_WIDTH + 1] = {
    "*...............", "**..............", "*#*.............",
    "*##*............", "*###*...........", "*####*..........",
    "*#####*.........", "*######*........", "*#######*.......",
    "*########*......", "*####*..........", "*##*#*..........",
    "*#*.*#*.........", "**...*#*........", "*.....*#*.......",
    "......*#*.......", ".......*#*......", "........*#*.....",
    ".........**.....", "..........*....."
};

static uint32_t saved[CURSOR_WIDTH * CURSOR_HEIGHT];
static uint32_t position_x, position_y;
static int visible;

static void restore_pixels(void) {
    if (!visible) return;
    for (uint32_t y = 0; y < CURSOR_HEIGHT; ++y)
        for (uint32_t x = 0; x < CURSOR_WIDTH; ++x)
            graphics_set_pixel(position_x + x, position_y + y,
                               saved[y * CURSOR_WIDTH + x]);
    visible = 0;
}

void cursor_init(uint32_t x, uint32_t y) {
    visible = 0;
    position_x = x;
    position_y = y;
}

void cursor_show(void) {
    if (visible || !graphics_is_available()) return;
    uint32_t max_x = graphics_width() > CURSOR_WIDTH ? graphics_width() - CURSOR_WIDTH : 0;
    uint32_t max_y = graphics_height() > CURSOR_HEIGHT ? graphics_height() - CURSOR_HEIGHT : 0;
    if (position_x > max_x) position_x = max_x;
    if (position_y > max_y) position_y = max_y;
    for (uint32_t y = 0; y < CURSOR_HEIGHT; ++y) {
        for (uint32_t x = 0; x < CURSOR_WIDTH; ++x) {
            saved[y * CURSOR_WIDTH + x] = graphics_get_pixel(position_x + x, position_y + y);
            if (shape[y][x] == '*') graphics_set_pixel(position_x + x, position_y + y, 0x07111C);
            else if (shape[y][x] == '#') graphics_set_pixel(position_x + x, position_y + y, 0xFFFFFF);
        }
    }
    visible = 1;
}

void cursor_hide(void) { restore_pixels(); }

void cursor_move(uint32_t x, uint32_t y) {
    restore_pixels();
    position_x = x;
    position_y = y;
    cursor_show();
}

uint32_t cursor_x(void) { return position_x; }
uint32_t cursor_y(void) { return position_y; }
