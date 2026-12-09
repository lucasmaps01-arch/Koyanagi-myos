#include <stdint.h>
#include <stddef.h>

#define VGA_WIDTH 80
#define VGA_HEIGHT 25

static volatile uint16_t *const vga = (uint16_t *)0xB8000;

static void clear_screen(void) {
    for (size_t i = 0; i < VGA_WIDTH * VGA_HEIGHT; i++)
        vga[i] = (uint16_t)' ' | (0x07 << 8);
}

static void print_at(size_t row, size_t col, const char *s, uint8_t color) {
    for (size_t i = 0; s[i]; i++)
        vga[row * VGA_WIDTH + col + i] = (uint16_t)s[i] | ((uint16_t)color << 8);
}

static inline void outb(uint16_t port, uint8_t value) {
    __asm__ volatile ("outb %0, %1" : : "a"(value), "Nd"(port));
}

static void move_cursor(size_t row, size_t col) {
    uint16_t pos = row * VGA_WIDTH + col;
    outb(0x3D4, 0x0F);              // "next value is the low byte"
    outb(0x3D5, pos & 0xFF);        // low 8 bits
    outb(0x3D4, 0x0E);              // "next value is the high byte"
    outb(0x3D5, (pos >> 8) & 0xFF); // high 8 bits
}

static inline uint8_t inb(uint16_t port) {
    uint8_t value;
    __asm__ volatile ("inb %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}

static size_t cur_row = 0, cur_col = 0;
static uint8_t text_color = 0x07;           // light grey on black

// ---- scancode set 1 -> ASCII (unshifted, US layout) ----
// Index = scancode (0x00..0x39). 0 means "not a printable key".
static const char scancode_map[58] = {
    0, 0, '1','2','3','4','5','6','7','8','9','0','-','=', '\b', '\t', // 0x00-0x0F
    'q','w','e','r','t','y','u','i','o','p','[',']','\n', 0, 'a','s',   // 0x10-0x1F
    'd','f','g','h','j','k','l',';','\'','`', 0, '\\','z','x','c','v',  // 0x20-0x2F
    'b','n','m',',','.','/', 0, '*', 0, ' '                             // 0x30-0x39
};

static int shift = 0;                        // 1 while a Shift key is held

static const char scancode_map_shifted[58] = {
    0, 0, '!','@','#','$','%','^','&','*','(',')','_','+', '\b', '\t', // 0x00-0x0F
    'Q','W','E','R','T','Y','U','I','O','P','{','}','\n', 0, 'A','S',   // 0x10-0x1F
    'D','F','G','H','J','K','L',':','"','~', 0, '|','Z','X','C','V',    // 0x20-0x2F
    'B','N','M','<','>','?', 0, '*', 0, ' '                             // 0x30-0x39
};

// ---- console primitives ----
static void newline(void) {
    cur_col = 0;
    cur_row = (cur_row + 1) % VGA_HEIGHT;   // wraps to top for now; scrolling comes later
}

static void backspace(void) {
    if (cur_col > 0) {
        cur_col--;
    } else if (cur_row > 0) {
        cur_row--;
        cur_col = VGA_WIDTH - 1;
    } else {
        return;                              // already at top-left, nothing to delete
    }
    vga[cur_row * VGA_WIDTH + cur_col] = (uint16_t)' ' | ((uint16_t)text_color << 8);
}

static void kputchar(char c) {
    if (c == '\n') {
        newline();
    } else if (c == '\b') {
        backspace();
    } else if (c == '\t') {
        do { kputchar(' '); } while (cur_col % 4 != 0);   // pad to next multiple of 4
    } else {
        vga[cur_row * VGA_WIDTH + cur_col] = (uint16_t)c | ((uint16_t)text_color << 8);
        cur_col++;
        if (cur_col >= VGA_WIDTH) newline();
    }
}

void kernel_main(void) {
    clear_screen();
    print_at(0, 0, "Koyanagi OS", 0x0F);
    cur_row = 2;
    cur_col = 0;
    move_cursor(cur_row, cur_col);

    int extended = 0;

    for (;;) {
        if (!(inb(0x64) & 1)) continue;
        uint8_t sc = inb(0x60);

        if (sc == 0xE0) { extended = 1; continue; }

        if (sc & 0x80) {                              // key release
            uint8_t key = sc & 0x7F;
            if (!extended && (key == 0x2A || key == 0x36)) shift = 0;   // Shift let go
            extended = 0;
            continue;
        }

        if (!extended && (sc == 0x2A || sc == 0x36)) { // Shift pressed
            shift = 1;
            continue;
        }

        if (extended) {
            if (sc == 0x48) {                         // up
                cur_row = (cur_row == 0) ? VGA_HEIGHT - 1 : cur_row - 1;
            } else if (sc == 0x50) {                  // down
                cur_row = (cur_row + 1) % VGA_HEIGHT;
            } else if (sc == 0x4B) {                  // left
                if (cur_col == 0) {
                    cur_col = VGA_WIDTH - 1;
                    cur_row = (cur_row == 0) ? VGA_HEIGHT - 1 : cur_row - 1;
                } else {
                    cur_col--;
                }
            } else if (sc == 0x4D) {                  // right
                cur_col++;
                if (cur_col >= VGA_WIDTH) {
                    cur_col = 0;
                    cur_row = (cur_row + 1) % VGA_HEIGHT;
                }
            }
        } else if (sc < sizeof(scancode_map)) {
            char c = shift ? scancode_map_shifted[sc] : scancode_map[sc];
            if (c) kputchar(c);
        }

        extended = 0;
        move_cursor(cur_row, cur_col);
    }
}