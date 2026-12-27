[BITS 32]

global trampoline_without_errorcode_start
global trampoline_without_errorcode_end
global vector_number

extern interrupt_handler


trampoline_without_errorcode_start:
    push eax
    mov eax, generate_collect_context
    jmp eax
trampoline_without_errorcode_end:


generate_collect_context:
    pop eax
    push ds
    push es
    push fs
    push gs
    push ss
    pusha
    mov eax, cr3
    push eax
    mov ebx, esp
    mov eax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    and esp, -16
    sub esp, 12
    push ebx
    call interrupt_handler
    mov esp, ebx
    pop eax
    mov ecx, cr3
    cmp eax, ecx
    je .old_value_cr3
    mov cr3, eax
.old_value_cr3:
    popa
    add esp, 4
    pop gs
    pop fs
    pop es
    pop ds
    add esp, 8
    iretd

