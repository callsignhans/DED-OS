global print_syscall
global get_esp

print_syscall:
    mov eax, [esp + 4]
    int 0x76
ret

get_esp:
    mov eax, esp
ret
