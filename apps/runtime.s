.intel_syntax noprefix
.text
# Entry at byte zero. R15 points to the four console functions in ABI v1.
entry:
    mov r14, rsp
    jmp .F0
read_byte: jmp [r15]
put_byte: jmp [r15+8]
write_all: jmp [r15+16]
print_int: jmp [r15+24]
bounds_error:
division_error:
    mov edi, 1
finish:
    mov eax, edi
    mov rsp, r14
    ret
