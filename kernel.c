#include "console.h"
#include "keyboard.h"

void kernel_main(void) {
    console_init();
    console_write_at(0, 0, "Koyanagi OS", 0x0F);
    console_set_cursor(2, 0);
    for (;;) keyboard_handle_input();
}
