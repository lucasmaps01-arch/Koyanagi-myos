#include <stdarg.h>
#include "kprintf.h"
#include "console.h"  
#include "serial.h"

static void out_char(char c) {
    console_putchar(c);
    if (c == '\n') serial_putc('\r');
    serial_putc(c);
}


static void print_str(const char *s) {
    if (!s) s = "(null)";
    while (*s) out_char(*s++);
}

static void print_uint(unsigned int n, unsigned int base) {
    char buf[32];
    int i = 0;
    if (n == 0) { out_char('0'); return; }
    while (n > 0) {
        buf[i++] = "0123456789abcdef"[n % base];
        n /= base;
    }
    while (i > 0) out_char(buf[--i]);
}

static void print_int(int n) {
    if (n < 0) {
        out_char('-');
        print_uint(0u - (unsigned int)n, 10);  // safe for INT_MIN
    } else {
        print_uint((unsigned int)n, 10);
    }
}

static void print_hex(unsigned int n) {
    print_uint(n, 16);
}

void kprintf(const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);

    for (; *fmt; fmt++) {
        if (*fmt != '%') { out_char(*fmt); continue; }

        switch (*++fmt) {
            case 'd': print_int(va_arg(args, int));              break;
            case 'u': print_uint(va_arg(args, unsigned int), 10); break;
            case 'x': print_hex(va_arg(args, unsigned int));     break;
            case 's': print_str(va_arg(args, const char *));     break;
            case 'c': out_char((char)va_arg(args, int));             break;
            case '%': out_char('%');                                 break;
        }
    }
    va_end(args);
}
