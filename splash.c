#include "splash.h"
#include "console.h"
#include "kprintf.h"
#include "graphics.h"
#include "timer.h"
extern const unsigned char image_data[];

#define COL_TITLE  0x0B  /* light cyan  */
#define COL_TEXT   0x0F  /* white       */
#define COL_DIM    0x08  /* dark grey   */
#define COL_OK     0x0A  /* light green */
#define COL_BRACK  0x07  /* light grey  */

/* 5x5 block font: K O Y A N G I  ('#' = filled cell) */
enum { G_K, G_O, G_Y, G_A, G_N, G_G, G_I };

static const char *const FONT[7][5] = {
    [G_K] = { "#   #", "#  # ", "###  ", "#  # ", "#   #" },
    [G_O] = { " ### ", "#   #", "#   #", "#   #", " ### " },
    [G_Y] = { "#   #", " # # ", "  #  ", "  #  ", "  #  " },
    [G_A] = { " ### ", "#   #", "#####", "#   #", "#   #" },
    [G_N] = { "#   #", "##  #", "# # #", "#  ##", "#   #" },
    [G_G] = { " ####", "#    ", "# ###", "#   #", " ### " },
    [G_I] = { "#####", "  #  ", "  #  ", "  #  ", "#####" },
};

/* K O Y A N A G I */
static const int NAME[] = { G_K, G_O, G_Y, G_A, G_N, G_A, G_G, G_I };
#define NAME_LEN   8
#define GLYPH_W    5
#define LOGO_W     (NAME_LEN * GLYPH_W + (NAME_LEN - 1))   /* 47 */

static size_t slen(const char *s) {
    size_t n = 0;
    while (s[n]) n++;
    return n;
}

static void write_centered(size_t row, const char *text, uint8_t color) {
    console_write_at(row, (VGA_WIDTH - slen(text)) / 2, text, color);
}

static void draw_logo(size_t top_row, uint8_t color) {
    size_t col = (VGA_WIDTH - LOGO_W) / 2;
    char line[LOGO_W + 1];

    for (size_t r = 0; r < 5; r++) {
        size_t k = 0;
        for (size_t g = 0; g < NAME_LEN; g++) {
            const char *src = FONT[NAME[g]][r];
            for (size_t c = 0; c < GLYPH_W; c++)
                line[k++] = (src[c] == '#') ? (char)0xDB : ' ';  /* 0xDB = full block in CP437 */
            if (g < NAME_LEN - 1) line[k++] = ' ';
        }
        line[k] = '\0';
        console_write_at(top_row + r, col, line, color);
    }
}

/* Crude busy-wait. Replace with a PIT timer later. */
static void delay(void) {
    for (volatile unsigned int i = 0; i < 20000000; i++) { }
}

static size_t log_row = 11;

static void boot_log(const char *msg) {
    console_write_at(log_row, 4,  "[",   COL_BRACK);
    console_write_at(log_row, 5,  " OK ", COL_OK);
    console_write_at(log_row, 9,  "]",   COL_BRACK);
    console_write_at(log_row, 11, msg,   COL_TEXT);
    log_row++;
    delay();
}

static void progress_bar(size_t row) {
    const size_t width = 40;
    size_t col = (VGA_WIDTH - (width + 2)) / 2;

    console_write_at(row, col, "[", COL_BRACK);
    console_write_at(row, col + width + 1, "]", COL_BRACK);

    for (size_t i = 0; i < width; i++) {
        console_write_at(row, col + 1 + i, "#", COL_TITLE);
        for (volatile unsigned int d = 0; d < 400000; d++) { }
    }
}

void splash_screen(void) {
    if (graphics_is_available()) {
        uint32_t width = graphics_width();
        uint32_t height = graphics_height();
        uint32_t center_x = width / 2;
        uint32_t center_y = height / 2;
        graphics_clear(0x000000);
        graphics_draw_rgb_image(center_x - 160, center_y - 150, 320, 200,
                                (const uint32_t *)image_data);
        graphics_draw_text(center_x - 44, center_y + 80, "KOYANAGI OS", 0xFFFFFF);
        graphics_draw_text(center_x - 52, center_y + 150, "PRESS ANY KEY", 0x777777);
        timer_sleep_ms(250);
        return;
    }
    console_init();

    draw_logo(2, COL_TITLE);
    write_centered(8, "version 0.1", COL_DIM);

    boot_log("Console initialized");
    boot_log("Keyboard driver loaded");
    boot_log("Kernel printf ready");

    progress_bar(20);
    write_centered(22, "Press any key to continue...", COL_DIM);

    console_set_cursor(24, 0);
}
