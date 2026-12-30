#include <stdbool.h>
#include <stdint.h>
#include "console.h"
#include "io.h"
#include "idt.h"
#include "keyboard.h"

#define KEY_QUEUE_SIZE 32
static volatile uint8_t key_queue[KEY_QUEUE_SIZE];
static volatile uint8_t queue_read, queue_write;

static void keyboard_irq(void) {
    uint8_t next = (uint8_t)((queue_write + 1) % KEY_QUEUE_SIZE);
    uint8_t scancode = inb(0x60);
    if (next != queue_read) {
        key_queue[queue_write] = scancode;
        queue_write = next;
    }
}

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
static int extended_key(uint8_t scancode) {
    switch (scancode) {
    case 0x48: return KEYBOARD_KEY_UP;
    case 0x50: return KEYBOARD_KEY_DOWN;
    case 0x4B: return KEYBOARD_KEY_LEFT;
    case 0x4D: return KEYBOARD_KEY_RIGHT;
    default: return 0;
    }
}

static int read_key(void) {
    if (queue_read == queue_write) return 0;
    uint8_t scancode = key_queue[queue_read];
    queue_read = (uint8_t)((queue_read + 1) % KEY_QUEUE_SIZE);
    if (scancode == 0xE0) { extended = true; return 0; }

    bool released = scancode & 0x80;
    uint8_t key = scancode & 0x7F;
    if (released) {
        if (!extended && key == 0x2A) left_shift = false;
        if (!extended && key == 0x36) right_shift = false;
        extended = false;
        return 0;
    }

    int character = 0;
    if (!extended && scancode == 0x2A) left_shift = true;
    else if (!extended && scancode == 0x36) right_shift = true;
    else if (!extended && scancode == 0x3A) caps_lock = !caps_lock;
    else if (!extended && scancode == 0x01) character = KEYBOARD_KEY_ESCAPE;
    else if (extended) character = extended_key(scancode);
    else if (scancode < sizeof(normal_map)) character = translate(scancode);

    extended = false;   
    return character;
}

void keyboard_init(void) {
    left_shift = right_shift = caps_lock = extended = false;
    queue_read = queue_write = 0;
    irq_register_handler(1, keyboard_irq);
    irq_unmask(1);
    __asm__ volatile ("sti");
}

void keyboard_handle_input(void) {
    int key = read_key();
    if (key > 0 && key < 256) console_putchar((char)key);
    else if (key == KEYBOARD_KEY_LEFT) console_move_cursor_left();
    else if (key == KEYBOARD_KEY_RIGHT) console_move_cursor_right();
    else if (key == KEYBOARD_KEY_UP) console_move_cursor_up();
    else if (key == KEYBOARD_KEY_DOWN) console_move_cursor_down();
}

char keyboard_getchar(void) {
    for (;;) {
        int key = keyboard_getkey();
        if (key < 256) return (char)key;
        if (key == KEYBOARD_KEY_LEFT) console_move_cursor_left();
        else if (key == KEYBOARD_KEY_RIGHT) console_move_cursor_right();
        else if (key == KEYBOARD_KEY_UP) console_move_cursor_up();
        else if (key == KEYBOARD_KEY_DOWN) console_move_cursor_down();
    }
}

int keyboard_getkey(void) {
    int key;
    while (!(key = keyboard_pollkey())) { }
    return key;
}

int keyboard_pollkey(void) { return read_key(); }
