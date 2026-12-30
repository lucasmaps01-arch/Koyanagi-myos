#ifndef KEYBOARD_H
#define KEYBOARD_H

#define KEYBOARD_KEY_LEFT  0x100
#define KEYBOARD_KEY_RIGHT 0x101
#define KEYBOARD_KEY_UP    0x102
#define KEYBOARD_KEY_DOWN  0x103
#define KEYBOARD_KEY_ESCAPE 0x104

void keyboard_init(void);
void keyboard_handle_input(void);
char keyboard_getchar(void);
int keyboard_getkey(void);
int keyboard_pollkey(void);

#endif
