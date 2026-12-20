.intel_syntax noprefix
# Test screen_write with a host framebuffer, without firmware.
.macro firmware offset
    ud2
.endm
.bss
services: .skip 8
pixels: .skip 1024000
.include "kernel/screen.s"
.text
.global main
main:
    lea rax,[rip+pixels]
    mov [rip+fb],rax
    mov qword ptr [rip+stride],2560
    mov qword ptr [rip+row],8
    mov qword ptr [rip+column],10
    mov al,27
    call screen_write
    mov al,91
    call screen_write
    mov al,72
    call screen_write
    mov rax,[rip+row]
    or rax,[rip+column]
    setne al
    movzx eax,al
    ret
.section .note.GNU-stack,"",@progbits
