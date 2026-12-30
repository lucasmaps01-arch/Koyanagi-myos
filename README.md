# Koyanagi OS

Koyanagi OS is a small 32-bit x86 hobby operating system written in freestanding C and NASM assembly. GRUB loads the kernel through the Multiboot v1 interface. The kernel initializes a graphics framebuffer, interrupt handling, a PIT timer, keyboard input, and serial output, then shows a boot splash and a graphical home screen.

This is an experimental learning project. It currently runs as a single-privilege kernel with no filesystem, process model, or persistent editor storage. The home screen's Files, Web, Terminal, and Settings tiles are visual placeholders; the Editor tile opens the in-memory text editor.

## Build and run

The build expects these tools to be installed and available on `PATH`:

- `i686-elf-gcc` and its 32-bit `libgcc`
- NASM
- GNU Make
- GRUB utilities including `grub-mkrescue`
- xorriso
- QEMU's `qemu-system-i386` to run the image

Build the kernel and bootable ISO:

```sh
make all
make myos.iso
```

Launch it in QEMU:

```sh
make run
```

The boot header asks GRUB for a 1024×768, 32-bit graphics mode. QEMU's RTC is set to local time by the run target. The graphical splash waits briefly, then asks for any key before showing the home screen.

## Controls

### Home screen

- Left and Right arrows move the selected tile.
- Enter or Space opens Editor when Editor is selected.
- The mouse does not select home screen tiles.

### Editor

- Type printable characters; Enter inserts a newline.
- Arrow keys move the text caret; Backspace deletes the previous character.
- Escape returns to the home screen.
- Click the Exit button, or press Tab to focus Exit and Enter to activate it.

Editor contents exist only in memory and are discarded when you leave Editor.

### Fallback text shell

If graphical framebuffer initialization fails, the home screen starts a text shell after the splash. Available commands:

| Command | Action |
| --- | --- |
| `help` | List commands |
| `clear` | Clear the console |
| `echo <text>` | Print text |
| `uptime` | Show PIT-based uptime in seconds |
| `sleep <milliseconds>` | Wait using the PIT timer |
| `reboot` | Request a reset through the keyboard controller |

## Project layout

| File or group | Purpose |
| --- | --- |
| `boot.asm`, `linker.ld` | Multiboot entry point, stack, requested display mode, and kernel layout |
| `kernel.c` | Kernel initialization and top-level boot sequence |
| `gdt.c`, `gdt_flush.asm` | Flat 32-bit kernel code/data GDT and segment reload |
| `idt.c`, `idt_stubs.asm` | Exception/IRQ gates, interrupt dispatch, and assembly entry stubs |
| `io.h` | Inline x86 port I/O helpers |
| `graphics.c`, `graphics.h` | Multiboot framebuffer setup, pixels, shapes, bitmap text, and image drawing |
| `image.asm`, `assets/image.raw` | Embedded 320×200 RGB splash image data |
| `splash.c`, `splash.h` | Graphical splash screen and text-mode fallback splash |
| `home.c`, `home.h` | Clock, dashboard tiles, and keyboard navigation |
| `editor.c`, `editor.h` | In-memory graphical text editor and Exit control |
| `cursor.c`, `cursor.h` | Standalone software cursor routines; retained but not used by the UI |
| `keyboard.c`, `keyboard.h` | IRQ-driven PS/2 keyboard queue and set-1 scancode translation |
| `mouse.c`, `mouse.h` | PS/2 mouse initialization and pointer/click state used by Editor's Exit button |
| `timer.c`, `timer.h` | PIT ticks, uptime, and millisecond sleep |
| `rtc.c`, `rtc.h` | CMOS real-time clock reads for the home screen |
| `console.c`, `console.h`, `scrolling.c`, `kprintf.c`, `kprintf.h` | Text console, scrolling, and kernel formatted output |
| `serial.c`, `serial.h` | COM1 serial initialization and output |
| `shell.c`, `shell.h` | Small fallback command shell |
| `Makefile`, `grub.cfg` | Build targets and GRUB boot configuration |
| `assets/logo.png` | Image source asset; the kernel currently embeds `assets/image.raw` instead |

The full project guide is provided separately from the repository README.
