.set PRINT_INCLUDED, 1
# Print a signed 64-bit value, including INT64_MIN.
print_int:
    sub rsp, 32
    lea rsi, [rsp+31]
    mov byte ptr [rsi], 10
    mov r8, rax
    test rax, rax
    jns 1f
    neg rax
1:  mov ecx, 10
2:  xor edx, edx
    div rcx
    add dl, '0'
    dec rsi
    mov [rsi], dl
    test rax, rax
    jnz 2b
    test r8, r8
    jns 3f
    dec rsi
    mov byte ptr [rsi], '-'
3:  lea rdx, [rsp+32]
    sub rdx, rsi
    call write_all
    add rsp, 32
    ret
