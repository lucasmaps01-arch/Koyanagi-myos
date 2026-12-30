MBALIGN  equ 1<<0
MEMINFO  equ 1<<1
VIDEO    equ 1<<2
FLAGS    equ MBALIGN | MEMINFO | VIDEO
MAGIC    equ 0x1BADB002
CHECKSUM equ -(MAGIC + FLAGS)

section .multiboot
align 4
dd MAGIC
dd FLAGS
dd CHECKSUM
times 5 dd 0    ; reserved address fields in the fixed Multiboot header layout
dd 0          ; request graphics mode
dd 1024       ; preferred width
dd 768        ; preferred height
dd 32         ; preferred depth

section .bss
align 16
stack_bottom:
resb 16384
stack_top:

section .text
global _start
extern kernel_main
_start:
    mov esp, stack_top
    push ebx                 ; Multiboot information pointer (second C argument)
    push eax                 ; Multiboot boot magic (first C argument)
    call kernel_main
    cli
.hang:
    hlt
    jmp .hang
