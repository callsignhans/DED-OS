global print_syscall
global exit_syscall
global get_esp

print_syscall:
    mov eax, [esp + 4]
    mov ecx, 0x32515
    int 0x76
ret

exit_syscall:
    mov eax, [esp + 4]
    mov ecx, 0x74268
    int 0x76
ret

get_esp:
    mov eax, esp
ret
