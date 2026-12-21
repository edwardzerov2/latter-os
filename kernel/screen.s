# GOP mode is sampled before ExitBootServices. Afterwards only pixel memory
# is touched. Neutral gray uses the same bytes on RGB and BGR displays.
.section .rodata
gop_guid:
    .long 0x9042a9de
    .short 0x23dc,0x4a38
    .byte 0x96,0xfb,0x7a,0xde,0xd0,0x80,0x51,0x6a
.bss
.align 8
gop: .skip 8
fb: .skip 8
fb_width: .skip 4
fb_height: .skip 4
fb_format: .skip 4
panel_visible: .skip 4
stride: .skip 8
pixel_count: .skip 8
column: .skip 8
row: .skip 8
escape_state: .skip 1
.text
find_screen:
    mov rax, [rip+services]
    lea rcx, [rip+gop_guid]
    xor edx, edx
    lea r8, [rip+gop]
    firmware 320
    test rax, rax
    jnz no_screen
    mov rax, [rip+gop]
    mov rax, [rax+24]
    mov rdx, [rax+8]
    cmp dword ptr [rdx+12], 1
    ja no_screen
    cmp dword ptr [rdx+4], 640
    jb no_screen
    mov ecx, [rdx+8]
    cmp ecx, 400
    jb no_screen
    cmp ecx, 16384
    ja no_screen
    mov r8d, [rdx+32]
    cmp r8d, [rdx+4]
    jb no_screen
    cmp r8d, 16384
    ja no_screen
    imul rcx, r8
    mov [rip+pixel_count], rcx
    shl rcx, 2
    cmp [rax+32], rcx
    jb no_screen
    shl r8, 2
    mov [rip+stride], r8
    mov rax, [rax+24]
    mov [rip+fb], rax
    mov eax,[rdx+4]
    mov [rip+fb_width],eax
    mov eax,[rdx+8]
    mov [rip+fb_height],eax
    mov eax,[rdx+12]
    mov [rip+fb_format],eax
no_screen:
    ret

# Return the top left pixel of the cursor cell.
cell:
    mov rdi, [rip+row]
    shl rdi, 4
    imul rdi, [rip+stride]
    add rdi, [rip+fb]
    mov rcx, [rip+column]
    shl rcx, 5
    add rdi, rcx
    ret
cursor:
    call cell
    mov rcx, [rip+stride]
    imul rcx, 15
    add rdi, rcx
    mov ecx, 7
    rep stosd
    ret
screen_write:
    cmp qword ptr [rip+fb], 0
    je no_screen
    movzx r8d, al
    mov eax, 0x171717
    call cursor
    # The game emits CSI H before drawing each board.
    cmp r8b, 27
    je escape_begin
    mov al, [rip+escape_state]
    mov byte ptr [rip+escape_state], 0
    cmp al, 1
    jne check_home
    cmp r8b, 91
    je escape_csi
check_home:
    cmp al, 2
    jne plain_byte
    cmp r8b, 72
    jne plain_byte
    mov qword ptr [rip+row], 0
    jmp carriage
escape_begin:
    mov byte ptr [rip+escape_state], 1
    jmp show_cursor
escape_csi:
    mov byte ptr [rip+escape_state], 2
    jmp show_cursor
plain_byte:
    cmp r8b, 12
    je erase_screen
    cmp r8b, 13
    je carriage
    cmp r8b, 10
    je advance
    cmp r8b, 8
    je back
    cmp r8b, 32
    jb show_cursor
    cmp r8b, 126
    jbe draw
    mov r8d, '?'
draw:
    call cell
    sub r8d, 32
    imul r8, 7
    lea rsi, [rip+glyphs]
    add rsi, r8
    mov r9d, 14
1:  mov dl, [rsi]
    mov ecx, 8
2:  mov eax, 0x171717
    test dl, 64
    jz 3f
    mov eax, 0xdadada
3:  stosd
    shl dl, 1
    loop 2b
    sub rdi, 32
    add rdi, [rip+stride]
    dec r9d
    test r9d, 1
    jnz 1b
    inc rsi
    test r9d, r9d
    jnz 1b
    inc qword ptr [rip+column]
    cmp qword ptr [rip+column], 80
    jb show_cursor
    mov qword ptr [rip+column], 0
advance:
    inc qword ptr [rip+row]
    cmp qword ptr [rip+row], 25
    jb show_cursor
    dec qword ptr [rip+row]
    mov rdi, [rip+fb]
    mov r8, [rip+stride]
    mov rsi, r8
    shl rsi, 4
    add rsi, rdi
    sub r8, 2560
    mov edx, 384
1:  mov ecx, 640
    rep movsd
    add rdi, r8
    add rsi, r8
    dec edx
    jnz 1b
    mov edx, 16
    mov eax, 0x171717
2:  mov ecx, 640
    rep stosd
    add rdi, r8
    dec edx
    jnz 2b
    jmp show_cursor
erase_screen:
    mov rdi, [rip+fb]
    mov rcx, [rip+pixel_count]
    mov eax, 0x171717
    rep stosd
    mov qword ptr [rip+row], 0
carriage:
    mov qword ptr [rip+column], 0
    jmp show_cursor
back:
    cmp qword ptr [rip+column], 0
    jne 1f
    cmp qword ptr [rip+row], 0
    je show_cursor
    dec qword ptr [rip+row]
    mov qword ptr [rip+column], 80
1:  dec qword ptr [rip+column]
show_cursor:
    mov eax, 0xaaaaaa
    jmp cursor
.section .rodata
.global glyphs
glyphs:
.include "kernel/font.inc"
.text
