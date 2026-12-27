global cli_api
global sti_api
global get_cs_api
global endless_loop
global lidt_api
global call_int_104
global outb_api
global inb_api
global get_eflags
global set_CR3_api
global get_CR3_api
global expose_bit_CR4_api
global clear_bit_CR4_api
global expose_bit_CR0_api
global clear_bit_CR0_api
global get_status_virtual_address_api

cli_api:
    cli
    ret

sti_api:
    sti
    ret

get_cs_api:
    mov eax, cs
    ret

get_eflags:
    pushfd
    pop eax
    ret

lidt_api:
    mov eax, [esp + 4]
    lidt [eax]
    ret

endless_loop:
    .start:
        jmp .start
    ret

call_int_104:
    int 104
    ret

outb_api:
    mov edx, [esp + 4]
    mov eax, [esp + 8]
    out dx, al
    ret

inb_api:
    mov edx, [esp + 4]
    mov eax, -1
    in al, dx
    ret

set_CR3_api:
    mov eax, [esp + 4]
    mov cr3, eax
    ret

get_CR3_api:
    mov eax, cr3
    ret

expose_bit_CR4_api:
    mov ecx, [esp + 4]
    mov eax, 1
    shl eax, cl
    mov ecx, cr4
    or ecx, eax
    mov cr4, ecx
    ret

clear_bit_CR4_api:
    mov ecx, [esp + 4]
    mov eax, 1
    shl eax, cl
    xor eax, -1;
    mov ecx, cr4
    and ecx, eax
    mov cr4, ecx
    ret

expose_bit_CR0_api:
    mov ecx, [esp + 4]
    mov eax, 1
    shl eax, cl
    mov ecx, cr0
    or ecx, eax
    mov cr0, ecx
    ret

clear_bit_CR0_api:
    mov ecx, [esp + 4]
    mov eax, 1
    shl eax, cl
    xor eax, -1;
    mov ecx, cr0
    and ecx, eax
    mov cr0, ecx
    ret

get_status_virtual_address:
    mov eax, cr0
    shl eax, 31
    ret
