global gdt_flush

section .text
gdt_flush:
    mov eax, [esp + 4]      ; pointer to gdt_ptr
    lgdt [eax]

    mov ax, 0x10            ; kernel data selector (entry 2 * 8)
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax

    jmp 0x08:.reload_cs     ; far jump reloads CS with kernel code selector (entry 1 * 8)
.reload_cs:
    ret

section .note.GNU-stack noalloc noexec nowrite progbits