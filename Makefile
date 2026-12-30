CC      = i686-elf-gcc
.DEFAULT_GOAL := all
CFLAGS  = -std=gnu99 -ffreestanding -O2 -Wall -Wextra
LDFLAGS = -T linker.ld -ffreestanding -O2 -nostdlib -Wl,-z,noexecstack

OBJS = boot.o kernel.o console.o keyboard.o scrolling.o kprintf.o splash.o serial.o gdt.o gdt_flush.o idt.o idt_stubs.o timer.o shell.o

gdt_flush.o: gdt_flush.asm
	nasm -f elf32 $< -o $@

idt_stubs.o: idt_stubs.asm
	nasm -f elf32 $< -o $@

all: myos.bin

boot.o: boot.asm
	nasm -f elf32 $< -o $@

%.o: %.c
	$(CC) -c $< -o $@ $(CFLAGS)

myos.bin: $(OBJS) linker.ld
	$(CC) $(LDFLAGS) -o $@ $(OBJS) -lgcc

run: myos.bin
	qemu-system-i386 -kernel myos.bin

clean:
	rm -f *.o myos.bin

.PHONY: all run clean
