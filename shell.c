#include <stdint.h>
#include "console.h"
#include "io.h"
#include "keyboard.h"
#include "kprintf.h"
#include "shell.h"
#include "timer.h"

#define LINE_SIZE 128

static int text_equal(const char *a, const char *b) {
    while (*a && *b && *a == *b) { ++a; ++b; }
    return *a == '\0' && *b == '\0';
}

static const char *skip_spaces(const char *s) {
    while (*s == ' ' || *s == '\t') ++s;
    return s;
}

static uint32_t parse_ms(const char *s, int *valid) {
    uint32_t value = 0;
    *valid = 0;
    s = skip_spaces(s);
    if (*s < '0' || *s > '9') return 0;
    *valid = 1;
    while (*s >= '0' && *s <= '9') {
        uint32_t digit = (uint32_t)(*s++ - '0');
        if (value > (0xFFFFFFFFu - digit) / 10) value = 0xFFFFFFFFu;
        else value = value * 10 + digit;
    }
    if (*skip_spaces(s) != '\0') *valid = 0;
    return value;
}

static void reboot(void) {
    kprintf("Rebooting...\n");
    while (inb(0x64) & 0x02) { }
    outb(0x64, 0xFE);
    for (;;) __asm__ volatile ("cli; hlt");
}

static void run_command(char *line) {
    char *args = line;
    while (*args && *args != ' ' && *args != '\t') ++args;
    if (*args) *args++ = '\0';
    args = (char *)skip_spaces(args);

    if (text_equal(line, "")) return;
    if (text_equal(line, "help")) {
        kprintf("Commands: help, clear, echo, uptime, sleep <ms>, reboot\n");
    } else if (text_equal(line, "clear")) {
        console_init();
    } else if (text_equal(line, "echo")) {
        kprintf("%s\n", args);
    } else if (text_equal(line, "uptime")) {
        kprintf("Uptime: %u seconds\n", timer_uptime_seconds());
    } else if (text_equal(line, "sleep")) {
        int valid;
        uint32_t milliseconds = parse_ms(args, &valid);
        if (!valid) kprintf("Usage: sleep <milliseconds>\n");
        else {
            timer_sleep_ms(milliseconds);
            kprintf("Slept for %u ms\n", milliseconds);
        }
    } else if (text_equal(line, "reboot")) {
        reboot();
    } else {
        kprintf("Unknown command: %s\n", line);
    }
}

void shell_run(void) {
    char line[LINE_SIZE];
    for (;;) {
        size_t length = 0;
        kprintf("> ");
        for (;;) {
            char c = keyboard_getchar();
            if (c == '\n') {
                console_putchar('\n');
                line[length] = '\0';
                break;
            }
            if (c == '\b') {
                if (length > 0) {
                    --length;
                    console_putchar('\b');
                }
                continue;
            }
            if (c >= ' ' && length + 1 < LINE_SIZE) {
                line[length++] = c;
                console_putchar(c);
            }
        }
        run_command(line);
    }
}
