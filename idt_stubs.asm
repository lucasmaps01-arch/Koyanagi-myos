BITS 32
section .text
extern idt_dispatch

%macro ISR_NOERR 1
global isr%1
isr%1:
    push dword 0
    push dword %1
    jmp interrupt_common
%endmacro
%macro ISR_ERR 1
global isr%1
isr%1:
    push dword %1
    jmp interrupt_common
%endmacro

%assign i 0
%rep 32
%if i = 8 || i = 10 || i = 11 || i = 12 || i = 13 || i = 14 || i = 17 || i = 21 || i = 29 || i = 30
    ISR_ERR i
%else
    ISR_NOERR i
%endif
%assign i i+1
%endrep
%assign i 0
%rep 16
global irq%+i
irq%+i:
    push dword 0
    push dword (32 + i)
    jmp interrupt_common
%assign i i+1
%endrep

interrupt_common:
    push ds
    push es
    push fs
    push gs
    pusha
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    push dword [esp + 52]
    push dword [esp + 52]
    call idt_dispatch
    add esp, 8
    popa
    pop gs
    pop fs
    pop es
    pop ds
    add esp, 8
    iretd

global idt_load
idt_load:
    mov eax, [esp + 4]
    lidt [eax]
    ret

section .rodata
align 4
global isr_stub_table
isr_stub_table:
%assign i 0
%rep 32
    dd isr%+i
%assign i i+1
%endrep
global irq_stub_table
irq_stub_table:
%assign i 0
%rep 16
    dd irq%+i
%assign i i+1
%endrep
section .note.GNU-stack noalloc noexec nowrite progbits
