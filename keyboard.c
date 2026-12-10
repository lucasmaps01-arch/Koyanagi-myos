#include <stdbool.h>
#include <stdint.h>
#include "console.h"
#include "io.h"

static const char normal_map[128] = {
    0,0,'1','2','3','4','5','6','7','8','9','0','-','=', '\b','\t',
    'q','w','e','r','t','y','u','i','o','p','[',']','\n',0,'a','s',
    'd','f','g','h','j','k','l',';','\'','\x60',0,'\\','z','x','c','v',
    'b','n','m',',','.','/',0,'*',0,' '
};
static const char shifted_map[128] = {
    0,0,'!','@','#','$','%','^','&','*','(',')','_','+', '\b','\t',
    'Q','W','E','R','T','Y','U','I','O','P','{','}','\n',0,'A','S',
    'D','F','G','H','J','K','L',':','"','~',0,'|','Z','X','C','V',
    'B','N','M','<','>','?',0,'*',0,' '
};
static bool left_shift, right_shift, caps_lock, extended;

static bool shift_is_down(void) { return left_shift || right_shift; }
static char translate(uint8_t scancode) {
    char base = normal_map[scancode];
    if (base >= 'a' && base <= 'z')
        return shift_is_down() != caps_lock ? shifted_map[scancode] : base;
    return shift_is_down() ? shifted_map[scancode] : base;
}
static void handle_extended(uint8_t scancode) {
    switch (scancode) {
    case 0x48: console_move_cursor_up(); break;
    case 0x50: console_move_cursor_down(); break;
    case 0x4B: console_move_cursor_left(); break;
    case 0x4D: console_move_cursor_right(); break;
    }
}
void keyboard_handle_input(void) {
    if (!(inb(0x64) & 1)) return;
    uint8_t scancode = inb(0x60);
    if (scancode == 0xE0) { extended = true; return; }
    bool released = scancode & 0x80;
    uint8_t key = scancode & 0x7F;
    if (released) {
        if (!extended && key == 0x2A) left_shift = false;
        if (!extended && key == 0x36) right_shift = false;
        extended = false; return;
    }
    if (!extended && scancode == 0x2A) left_shift = true;
    else if (!extended && scancode == 0x36) right_shift = true;
    else if (!extended && scancode == 0x3A) caps_lock = !caps_lock;
    else if (extended) handle_extended(scancode);
    else if (scancode < sizeof(normal_map)) {
        char character = translate(scancode);
        if (character) console_putchar(character);
    }
    extended = true;
}
