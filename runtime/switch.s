.intel_syntax noprefix
.text
.global switch_stack
# System V AMD64, integer-only kernel. Caller-saved registers may change.
switch_stack:
    push rbp
    push rbx
    push r12
    push r13
    push r14
    push r15
    mov [rdi],rsp
    mov rsp,rsi
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pop rbp
    ret
.section .note.GNU-stack,"",@progbits
