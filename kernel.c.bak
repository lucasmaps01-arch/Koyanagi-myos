#include "console.h"
#include "keyboard.h"
#include "kprintf.h"
#include "splash.h"
#include "serial.h"
#include "gdt.h"
#include "idt.h"
#include "timer.h"
#include "shell.h"
#include "graphics.h"
#include <stdint.h>

void kernel_main(uint32_t multiboot_magic, uint32_t multiboot_info_address) {
    gdt_init();
    idt_init();
    if (multiboot_magic == 0x2BADB002u)
        graphics_init(multiboot_info_address);
    timer_init(100);
    serial_init();
    keyboard_init();      
    splash_screen();
    keyboard_getchar();   
    console_init();      

    uint16_t cs;
    __asm__ volatile ("mov %%cs, %0" : "=r"(cs));
    kprintf("GDT loaded, CS=0x%x\n", cs);

    kprintf("Welcome to Koyanagi OS\n");
    shell_run();
}
