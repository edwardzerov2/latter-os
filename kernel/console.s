# 16550-compatible COM1 at 115200 8N1. Never block on an absent UART.
.bss
has_serial: .skip 1
shift: .skip 1
extended: .skip 1
.text
serial_init:
    mov dx, 0x3fd
    in al, dx
    cmp al, 255
    je 1f
    mov byte ptr [rip+has_serial], 1
    mov dx, 0x3f9
    xor eax, eax
    out dx, al
    mov dx, 0x3fb
    mov al, 128
    out dx, al
    mov dx, 0x3f8
    mov al, 1
    out dx, al
    inc dx
    xor eax, eax
    out dx, al
    mov dx, 0x3fb
    mov al, 3
    out dx, al
    inc dx
    out dx, al
1:  ret
serial_write:
    cmp byte ptr [rip+has_serial], 0
    je 3f
    mov ah, al
    mov ecx, 65536
    mov dx, 0x3fd
1:  in al, dx
    test al, 32
    jnz 2f
    loop 1b
    ret
2:  mov dx, 0x3f8
    mov al, ah
    out dx, al
3:  ret
native_out:
    push rax
    call serial_write
    pop rax
    jmp screen_write

# Poll COM1 and a translated PS/2 keyboard (scan code set 1).
native_read:
    cmp rax, -1
    jl input_error
    cmp rax, 2147483647
    jg input_error
    mov [rip+timeout_remaining], rax
native_poll:
    pause
    cmp byte ptr [rip+lab_mode],0
    je legacy_input
    device_call devices_poll
    test eax,eax
    jnz key_ready
legacy_input:
    cmp byte ptr [rip+has_serial], 0
    je keyboard
    mov dx, 0x3fd
    in al, dx
    test al, 1
    jz keyboard
    mov dx, 0x3f8
    in al, dx
    movzx eax, al
    ret
key_ready:
    ret
keyboard:
    mov dx, 0x64
    in al, dx
    cmp al, 255
    je native_empty
    test al, 1
    jz native_empty
    mov ah, al
    mov dx, 0x60
    in al, dx
    test ah, 0xe0
    jnz native_empty
    cmp al, 0xe0
    je prefix
    cmp byte ptr [rip+extended], 0
    je regular
    mov byte ptr [rip+extended], 0
    cmp al, 28
    jne native_empty
regular:
    movzx ecx, al
    and ecx, 127
    cmp ecx, 42
    je shift_key
    cmp ecx, 54
    je shift_key
    cmp ecx, 29
    je ctrl_key
    cmp al, 58
    jae native_empty
    lea rdx, [rip+keys]
    test byte ptr [rip+shift], 1
    jz 1f
    lea rdx, [rip+shift_keys]
1:  movzx eax, byte ptr [rdx+rcx]
    test eax, eax
    jz native_empty
    test byte ptr [rip+shift], 2
    jz 2f
    or al, 32
    cmp al, 'u'
    jne native_empty
    mov eax, 21
2:  ret
prefix:
    mov byte ptr [rip+extended], 1
    jmp native_empty
shift_key:
    mov cl, 1
    jmp modifier
ctrl_key:
    mov cl, 2
modifier:
    test al, 128
    jnz released
    or [rip+shift], cl
    jmp native_empty
released:
    not cl
    and [rip+shift], cl
    jmp native_empty
native_empty:
    cmp qword ptr [rip+timeout_remaining], -1
    je native_poll
    cmp qword ptr [rip+timeout_remaining], 0
    je timed_out
    device_call devices_wait_tick
    dec qword ptr [rip+timeout_remaining]
    jmp native_poll
.section .rodata
keys:
    .byte 0,0
    .ascii "1234567890-="
    .byte 8,0
    .ascii "qwertyuiop[]"
    .byte 13,0
    .ascii "asdfghjkl;"
    .byte 39,96,0,92
    .ascii "zxcvbnm,./"
    .byte 0,42,0,32
shift_keys:
    .byte 0,0
    .ascii "!@#$%^&*()_+"
    .byte 8,0
    .ascii "QWERTYUIOP{}"
    .byte 13,0
    .ascii "ASDFGHJKL:"
    .byte 34,126,0,124
    .ascii "ZXCVBNM<>?"
    .byte 0,42,0,32
.text
