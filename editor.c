#include <stddef.h>
#include <stdint.h>
#include "editor.h"
#include "graphics.h"
#include "keyboard.h"
#include "mouse.h"
#include "timer.h"

#define EDITOR_MARGIN 48
#define EDITOR_TOP 150
#define EDITOR_SCALE 2
#define EDITOR_CELL_W (8 * EDITOR_SCALE)
#define EDITOR_CELL_H (12 * EDITOR_SCALE)
#define EDITOR_COLUMNS ((1024 - EDITOR_MARGIN * 2) / EDITOR_CELL_W)
#define EDITOR_ROWS ((768 - EDITOR_TOP - 40) / EDITOR_CELL_H)
#define EDITOR_CAPACITY (EDITOR_COLUMNS * EDITOR_ROWS)
#define EDITOR_BG 0x05080B
#define EDITOR_FG 0xE4EAF0

static char buffer[EDITOR_CAPACITY];
static size_t length, position;

static void index_to_cell(size_t index, uint32_t *column, uint32_t *row) {
    uint32_t x = 0, y = 0;
    for (size_t i = 0; i < index && i < length; ++i) {
        if (buffer[i] == '\n' || ++x == EDITOR_COLUMNS) {
            x = 0;
            ++y;
        }
    }
    *column = x;
    *row = y;
}

static void draw_cell(size_t index) {
    uint32_t column, row;
    index_to_cell(index, &column, &row);
    if (row >= EDITOR_ROWS) return;
    uint32_t x = EDITOR_MARGIN + column * EDITOR_CELL_W;
    uint32_t y = EDITOR_TOP + row * EDITOR_CELL_H;
    graphics_fill_rect(x, y, EDITOR_CELL_W, EDITOR_CELL_H, EDITOR_BG);
    if (index < length && buffer[index] != '\n')
        graphics_draw_text_scaled(x, y, (char[]){buffer[index], '\0'}, EDITOR_FG,
                                  EDITOR_SCALE);
}

static void draw_cursor(void) {
    uint32_t column, row;
    index_to_cell(position, &column, &row);
    if (row >= EDITOR_ROWS) return;
    uint32_t x = EDITOR_MARGIN + column * EDITOR_CELL_W;
    uint32_t y = EDITOR_TOP + row * EDITOR_CELL_H + EDITOR_CELL_H - 3;
    graphics_fill_rect(x, y, EDITOR_CELL_W - 4, 2, 0xF15A24);
}

static void erase_cursor(void) {
    draw_cell(position);
}

static uint32_t exit_button_x(void) {
    return graphics_width() - EDITOR_MARGIN - 116;
}

static void draw_exit_button(void) {
    uint32_t x = exit_button_x();
    uint32_t color = 0x93B8D0;
    graphics_fill_rect(x + 1, 43, 114, 35, EDITOR_BG);
    graphics_draw_line(x, 42, x + 115, 42, color);
    graphics_draw_line(x, 42, x, 78, color);
    graphics_draw_line(x + 115, 42, x + 115, 78, color);
    graphics_draw_line(x, 78, x + 115, 78, color);
    graphics_draw_text_scaled(x + 29, 51, "EXIT", EDITOR_FG, 2);
}

static void draw_frame(void) {
    graphics_clear(EDITOR_BG);
    draw_exit_button();
    uint32_t hint_width = 17 * 8;
    graphics_draw_text_scaled(exit_button_x() - (hint_width - 116) / 2, 88,
                              "PRESS ESC TO EXIT", 0x93B8D0, 1);
}

static void insert_character(char character) {
    if (length >= EDITOR_CAPACITY || position >= EDITOR_CAPACITY) return;
    for (size_t i = length; i > position; --i) buffer[i] = buffer[i - 1];
    buffer[position++] = character;
    ++length;
}

static void delete_previous(void) {
    if (!position) return;
    for (size_t i = position - 1; i + 1 < length; ++i) buffer[i] = buffer[i + 1];
    --position;
    --length;
}

static size_t line_start(size_t index) {
    while (index && buffer[index - 1] != '\n') --index;
    return index;
}

static size_t line_end(size_t index) {
    while (index < length && buffer[index] != '\n') ++index;
    return index;
}

static void move_vertical(int direction) {
    size_t start = line_start(position);
    size_t column = position - start;
    if (direction < 0) {
        if (!start) return;
        size_t previous_end = start - 1;
        size_t previous_start = line_start(previous_end);
        size_t previous_length = previous_end - previous_start;
        position = previous_start + (column < previous_length ? column : previous_length);
    } else {
        size_t current_end = line_end(position);
        if (current_end >= length) return;
        size_t next_start = current_end + 1;
        size_t next_length = line_end(next_start) - next_start;
        position = next_start + (column < next_length ? column : next_length);
    }
}

void editor_run(void) {
    length = position = 0;
    draw_frame();
    draw_cursor();
    for (;;) {
        uint32_t click_x, click_y;
        if (mouse_poll_click(&click_x, &click_y)) {
            uint32_t exit_x = exit_button_x();
            if (click_x >= exit_x && click_x <= exit_x + 115 &&
                click_y >= 42 && click_y <= 78) return;
        }
        int key = keyboard_pollkey();
        if (key == KEYBOARD_KEY_ESCAPE) return;

        if (!key) {
            timer_sleep_ms(8);
            continue;
        }

        size_t old_position = position;
        size_t old_length = length;
        erase_cursor();
        if (key == KEYBOARD_KEY_LEFT) {
            if (position) --position;
        } else if (key == KEYBOARD_KEY_RIGHT) {
            if (position < length) ++position;
        } else if (key == KEYBOARD_KEY_UP) move_vertical(-1);
        else if (key == KEYBOARD_KEY_DOWN) move_vertical(1);
        else if (key == '\b') delete_previous();
        else if (key == '\n') insert_character('\n');
        else if (key >= ' ' && key <= '~') insert_character((char)key);

        if (length != old_length || position != old_position) {
            size_t first = position < old_position ? position : old_position;
            size_t last = length > old_length ? length : old_length;
            if (last >= EDITOR_CAPACITY) last = EDITOR_CAPACITY - 1;
            if (length != old_length) {
                for (size_t i = first; i <= last; ++i) draw_cell(i);
            } else {
                draw_cell(old_position);
            }
            draw_cursor();
        } else {
            draw_cursor();
        }
    }
}
