#include "boot.h"
#include "console.h"
#include "kprintf.h"

#define COL_TITLE  0x0B  /* light cyan  */
#define COL_TEXT   0x0F  /* white       */
#define COL_DIM    0x08  /* dark grey   */
#define COL_OK     0x0A  /* light green */
#define COL_BRACK  0x07  /* light grey  */

static size_t slen(const char *s) {
    size_t n = 0;
    while (s[n]) n++;
    return n;
}

static void write_centered(size_t row, const char *text, uint8_t color) {
    console_write_at(row, (VGA_WIDTH - slen(text)) / 2, text, color);
}

/* Crude busy-wait. Replace with a timer (PIT) later. */
static void delay(void) {
    for (volatile unsigned int i = 0; i < 20000000; i++) { }
}

static size_t log_row = 9;

static void boot_log(const char *msg) {
    console_write_at(log_row, 4,  "[",  COL_BRACK);
    console_write_at(log_row, 5,  " OK ", COL_OK);
    console_write_at(log_row, 9,  "]",  COL_BRACK);
    console_write_at(log_row, 11, msg,  COL_TEXT);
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

void boot_screen(void) {
    console_init();

    write_centered(2, "+===========================+", COL_TITLE);
    write_centered(3, "|        KOYANAGI  OS       |", COL_TITLE);
    write_centered(4, "+===========================+", COL_TITLE);
    write_centered(6, "version 0.1", COL_DIM);

    boot_log("Console initialized");
    boot_log("Keyboard driver loaded");
    boot_log("Kernel printf ready");

    progress_bar(20);
    write_centered(22, "Press any key to continue...", COL_DIM);

    console_set_cursor(24, 0);
}