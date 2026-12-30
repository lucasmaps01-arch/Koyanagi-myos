#include <stdint.h>
#include "graphics.h"
#include "home.h"
#include "keyboard.h"
#include "kprintf.h"
#include "console.h"
#include "shell.h"
#include "rtc.h"
#include "timer.h"
#include "mouse.h"
#include "editor.h"

#define TILE_COUNT 5
#define TILE_WIDTH 104
#define TILE_GAP 38
#define SELECTED_TILE_TOP 175

struct tile_info {
    const char *name;
    uint32_t top;
    uint32_t top_color;
    uint32_t peak_color;
};

static const struct tile_info tiles[TILE_COUNT] = {
    {"FILES", 380, 0x121A22, 0x9CC5D7},
    {"WEB", 225, 0x1B2934, 0xB4DDEE},
    {"TERMINAL", 190, 0x1B2934, 0xB4DDEE},
    {"EDITOR", 290, 0x1B2934, 0xB4DDEE},
    {"SETTINGS", 410, 0x121A22, 0x9CC5D7}
};

static const char *const weekdays[7] = {
    "SUNDAY", "MONDAY", "TUESDAY", "WEDNESDAY", "THURSDAY", "FRIDAY", "SATURDAY"
};
static const char *const months[12] = {
    "JANUARY", "FEBRUARY", "MARCH", "APRIL", "MAY", "JUNE",
    "JULY", "AUGUST", "SEPTEMBER", "OCTOBER", "NOVEMBER", "DECEMBER"
};

static void draw_clock(const struct rtc_datetime *now) {
    char time_text[6] = {
        (char)('0' + now->hour / 10), (char)('0' + now->hour % 10), ':',
        (char)('0' + now->minute / 10), (char)('0' + now->minute % 10), '\0'
    };
    char date_text[40];
    const char *weekday = now->weekday >= 1 && now->weekday <= 7
        ? weekdays[now->weekday - 1] : "";
    const char *month = now->month >= 1 && now->month <= 12
        ? months[now->month - 1] : "";
    uint32_t n = 0;
    while (*weekday) date_text[n++] = *weekday++;
    if (n) date_text[n++] = ' ';
    if (now->day >= 10) date_text[n++] = (char)('0' + now->day / 10);
    date_text[n++] = (char)('0' + now->day % 10);
    date_text[n++] = ' ';
    while (*month) date_text[n++] = *month++;
    date_text[n] = '\0';

    graphics_fill_rect(28, 20, 340, 112, 0x05080B);
    graphics_draw_text_scaled(42, 30, time_text, 0xE4EAF0, 6);
    graphics_draw_text_scaled(43, 104, date_text, 0x93B8D0, 1);
}

static uint32_t mix_color(uint32_t a, uint32_t b, uint32_t amount, uint32_t total) {
    uint32_t result = 0;
    for (uint32_t shift = 0; shift < 24; shift += 8) {
        uint32_t left = (a >> shift) & 0xFF;
        uint32_t right = (b >> shift) & 0xFF;
        uint32_t value = (left * (total - amount) + right * amount) / total;
        result |= value << shift;
    }
    return result;
}

static void draw_tile_gradient(uint32_t x, uint32_t top, uint32_t width,
                               uint32_t line_y, const struct tile_info *tile) {
    uint32_t peak_y = line_y;
    uint32_t bottom_y = graphics_height() - 120;
    if (top >= peak_y) top = peak_y - 1;
    for (uint32_t y = top; y < bottom_y; ++y) {
        uint32_t color;
        if (y <= peak_y)
            color = mix_color(tile->top_color, tile->peak_color, y - top, peak_y - top);
        else
            color = mix_color(tile->peak_color, 0x05080B, y - peak_y, bottom_y - peak_y);
        graphics_fill_rect(x, y, width, 1, color);
    }
}

static void draw_folder(uint32_t x, uint32_t y) {
    uint32_t c = 0xFFFFFF;
    graphics_draw_line(x, y + 8, x + 13, y + 8, c);
    graphics_draw_line(x + 13, y + 8, x + 18, y + 13, c);
    graphics_draw_line(x + 18, y + 13, x + 38, y + 13, c);
    graphics_draw_line(x + 38, y + 13, x + 38, y + 38, c);
    graphics_draw_line(x + 38, y + 38, x, y + 38, c);
    graphics_draw_line(x, y + 38, x, y + 8, c);
}

static void draw_globe(uint32_t x, uint32_t y) {
    graphics_draw_text_scaled(x + 4, y, "O", 0xFFFFFF, 5);
    graphics_draw_line(x + 24, y + 3, x + 24, y + 32, 0xFFFFFF);
    graphics_draw_line(x + 7, y + 18, x + 41, y + 18, 0xFFFFFF);
}

static void draw_terminal(uint32_t x, uint32_t y) {
    graphics_draw_text_scaled(x, y, ">_", 0xFFFFFF, 5);
}

static void draw_pencil(uint32_t x, uint32_t y) {
    graphics_draw_line(x + 7, y + 32, x + 13, y + 10, 0xFFFFFF);
    graphics_draw_line(x + 13, y + 10, x + 37, y + 1, 0xFFFFFF);
    graphics_draw_line(x + 37, y + 1, x + 43, y + 8, 0xFFFFFF);
    graphics_draw_line(x + 43, y + 8, x + 20, y + 31, 0xFFFFFF);
    graphics_draw_line(x + 20, y + 31, x + 7, y + 32, 0xFFFFFF);
    graphics_draw_line(x + 31, y + 7, x + 37, y + 13, 0xFFFFFF);
}

static void draw_settings(uint32_t x, uint32_t y) {
    graphics_draw_line(x, y + 10, x + 42, y + 10, 0xFFFFFF);
    graphics_draw_line(x, y + 30, x + 42, y + 30, 0xFFFFFF);
    graphics_fill_rect(x + 11, y + 5, 4, 11, 0xFFFFFF);
    graphics_fill_rect(x + 29, y + 25, 4, 11, 0xFFFFFF);
}

static void draw_tile(uint32_t index, uint32_t x, uint32_t line_y,
                      int selected) {
    const struct tile_info *tile = &tiles[index];
    uint32_t top = selected ? SELECTED_TILE_TOP : tile->top;
    struct tile_info style = *tile;
    if (selected) {
        style.top_color = 0x492013;
        style.peak_color = 0xF15A24;
    }
    draw_tile_gradient(x, top, TILE_WIDTH, line_y, &style);
    uint32_t icon_x = x + (TILE_WIDTH - 48) / 2;
    uint32_t icon_y = top + 48;
    if (index == 0) draw_folder(icon_x + 5, icon_y);
    else if (index == 1) draw_globe(icon_x, icon_y);
    else if (index == 2) draw_terminal(icon_x - 1, icon_y);
    else if (index == 3) draw_pencil(icon_x, icon_y);
    else draw_settings(icon_x, icon_y);
}

static void centered_text(uint32_t center_x, uint32_t y, const char *text,
                          uint32_t color) {
    uint32_t length = 0;
    while (text[length]) ++length;
    graphics_draw_text_transparent(center_x - length * 4, y, text, color);
}

static void draw_tile_label(uint32_t index, uint32_t x, uint32_t line_y,
                            uint32_t selected) {
    uint32_t center = x + TILE_WIDTH / 2;
    centered_text(center, line_y + 20, tiles[index].name, 0xE4EAF0);
    if (index == selected) centered_text(center, line_y + 48, "IN FOCUS", 0x91B8D0);
}

static void draw_home(uint32_t selected) {
    uint32_t width = graphics_width();
    uint32_t height = graphics_height();
    uint32_t line_y = height - 214;
    uint32_t total_width = TILE_COUNT * TILE_WIDTH + (TILE_COUNT - 1) * TILE_GAP;
    uint32_t start_x = (width - total_width) / 2;
    graphics_clear(0x05080B);

    struct rtc_datetime now;
    rtc_read(&now);
    draw_clock(&now);
    for (uint32_t i = 0; i < TILE_COUNT; ++i)
        draw_tile(i, start_x + i * (TILE_WIDTH + TILE_GAP), line_y,
                  i == selected);

    for (uint32_t i = 0; i < TILE_COUNT; ++i)
        draw_tile_label(i, start_x + i * (TILE_WIDTH + TILE_GAP), line_y, selected);
}

static void redraw_home(uint32_t selected) {
    draw_home(selected);
}

static void redraw_changed_tiles(uint32_t old_selected, uint32_t selected) {
    uint32_t line_y = graphics_height() - 214;
    uint32_t bottom = graphics_height() - 120;
    uint32_t total_width = TILE_COUNT * TILE_WIDTH + (TILE_COUNT - 1) * TILE_GAP;
    uint32_t start_x = (graphics_width() - total_width) / 2;
    for (uint32_t i = 0; i < TILE_COUNT; ++i) {
        if (i != old_selected && i != selected) continue;
        uint32_t top = tiles[i].top;
        if (i == old_selected || i == selected) top = SELECTED_TILE_TOP;
        uint32_t x = start_x + i * (TILE_WIDTH + TILE_GAP);
        graphics_fill_rect(x, top, TILE_WIDTH, bottom - top, 0x05080B);
        draw_tile(i, x, line_y, i == selected);
        draw_tile_label(i, x, line_y, selected);
    }
}

static void open_editor(void) {
    editor_run();
}

void home_screen(void) {
    if (!graphics_is_available()) {
        console_init();
        kprintf("Welcome to Koyanagi OS\n");
        shell_run();
    }

    mouse_init();
    uint32_t selected = 2;
    redraw_home(selected);
    uint32_t last_rtc_tick = timer_ticks();
    uint16_t last_minute = 0xFFFF;
    for (;;) {
        int key = keyboard_pollkey();
        uint32_t old_selected = selected;
        if (key == KEYBOARD_KEY_LEFT)
            selected = selected == 0 ? TILE_COUNT - 1 : selected - 1;
        else if (key == KEYBOARD_KEY_RIGHT)
            selected = (selected + 1) % TILE_COUNT;
        else if ((key == '\n' || key == ' ') && selected == 3) {
            open_editor();
            redraw_home(selected);
            old_selected = selected;
        }
        if (selected != old_selected) {
            redraw_changed_tiles(old_selected, selected);
        }

        uint32_t ticks_now = timer_ticks();
        if ((uint32_t)(ticks_now - last_rtc_tick) >= 20) {
            struct rtc_datetime now;
            rtc_read(&now);
            uint16_t minute = (uint16_t)(now.hour * 60 + now.minute);
            if (minute != last_minute) {
                draw_clock(&now);
                last_minute = minute;
            }
            last_rtc_tick = ticks_now;
        }
        timer_sleep_ms(8);
    }
}
