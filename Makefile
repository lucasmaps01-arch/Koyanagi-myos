CC      = i686-elf-gcc
.DEFAULT_GOAL := all
CFLAGS  = -std=gnu99 -ffreestanding -O2 -Wall -Wextra
LDFLAGS = -T linker.ld -ffreestanding -O2 -nostdlib -Wl,-z,noexecstack

OBJS = boot.o kernel.o console.o keyboard.o scrolling.o kprintf.o splash.o serial.o gdt.o gdt_flush.o idt.o idt_stubs.o timer.o shell.o graphics.o image.o home.o cursor.o rtc.o mouse.o editor.o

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


clean:
	rm -f *.o myos.bin

.PHONY: all run clean

image.o: image.asm assets/image.raw
	nasm -f elf32 image.asm -o image.o

myos.iso: myos.bin grub.cfg
	mkdir -p iso/boot/grub
	cp myos.bin iso/boot/
	cp grub.cfg iso/boot/grub/
	grub-mkrescue -o myos.iso iso

run: myos.iso
	qemu-system-i386 -cdrom myos.iso -boot d -serial stdio -rtc base=localtime
