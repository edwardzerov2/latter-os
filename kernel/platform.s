.intel_syntax noprefix
# Microsoft x64 calling convention at the UEFI boundary. R10 holds argument 5.
.macro firmware offset
    push rbp
    mov rbp, rsp
    and rsp, -16
    sub rsp, 48
    mov [rsp+32], r10
    mov [rsp+40], r11
    call [rax+\offset]
    mov rsp, rbp
    pop rbp
.endm

.data
# One real DIR64 relocation also lets firmware relocate this PE image.
.align 8
stack_address: .quad stack_end
.bss
.align 16
image_handle: .skip 8
firmware_rsp: .skip 8
services: .skip 8
console_in: .skip 8
console_out: .skip 8
event_index: .skip 8
timeout_remaining: .skip 8
key: .skip 4
wide: .skip 4
native_mode: .skip 1
lab_mode: .skip 1
.align 16
map_key: .skip 8
map_size: .skip 8
desc_size: .skip 8
desc_version: .skip 8
memory_map: .skip 262144
.align 16
kernel_stack: .skip 1048576
stack_end:
.align 16
native_list_buffer: .skip 2048

.text
.include "kernel/devices.s"
.global efi_main
efi_main:
    push rbp
    push rbx
    push rdi
    push rsi
    push r12
    push r13
    push r14
    push r15
    cld
    mov [rip+firmware_rsp], rsp
    mov [rip+image_handle], rcx
    mov rax, [rdx+48]
    mov [rip+console_in], rax
    mov rax, [rdx+64]
    mov [rip+console_out], rax
    mov rax, [rdx+96]
    mov [rip+services], rax
    mov byte ptr [rip+native_mode], 0
    mov rdi,[rdx+24]
    mov esi,[rdx+32]
    mov edx,[rdx+8]
    device_call firmware_snapshot
    mov rax,[rip+services]
    xor ecx, ecx
    xor edx, edx
    xor r8d, r8d
    xor r9d, r9d
    firmware 256                  # SetWatchdogTimer(0,0,0,NULL)
    mov al, 12
    call put_byte
run_shell:
    mov rsp, [rip+stack_address]
    call .F0
    xor edi, edi
finish:
    mov rsp, [rip+stack_address]
    cmp byte ptr [rip+native_mode], 0
    je firmware_finish
    cmp edi,44
    jb halt
    cmp edi,46
    jbe query_device
    cmp edi,51
    je native_snake
    cmp edi,50
    je native_gamefile
    cmp edi,49
    je native_storage_check
    cmp edi,53
    je native_list_root
    cmp edi,56
    je native_list_efi
    cmp edi,57
    je native_list_games
    cmp edi,68
    je game_probe
    cmp edi,67
    je open_display
    cmp edi,63
    jae runtime_query
    cmp edi,60
    jb .pc_commands
    cmp edi,62
    ja halt
    mov esi,edi
    lea rdi,[rip+pc_buffer]
    device_call memory_report
    jmp .pc_output
.pc_commands:
    cmp edi,58
    je pc_query
    cmp edi,59
    je pc_query
    jmp halt
firmware_finish:
    cmp edi,43
    jne normal_finish
    mov byte ptr [rip+lab_mode],1
    jmp handoff
normal_finish:
    cmp edi,47
    je launch_game
    cmp edi,48
    je storage_check
    cmp edi,52
    je firmware_list_root
    cmp edi,54
    je firmware_list_efi
    cmp edi,55
    je firmware_list_games
    cmp edi, 42
    je handoff
    mov rsp, [rip+firmware_rsp]
    pop r15
    pop r14
    pop r13
    pop r12
    pop rsi
    pop rdi
    pop rbx
    pop rbp
    xor eax, eax
    ret
launch_game:
    call launch_snake
    jmp run_shell
storage_check:
    call storage_roundtrip
    jmp run_shell
halt:
    cli
    hlt
    jmp halt

handoff:
    call find_screen
    mov ebx, 3
map_retry:
    mov qword ptr [rip+map_size], 262144
    lea rcx, [rip+map_size]
    lea rdx, [rip+memory_map]
    lea r8, [rip+map_key]
    lea r9, [rip+desc_size]
    lea r10, [rip+desc_version]
    mov rax, [rip+services]
    firmware 56                   # GetMemoryMap
    test rax, rax
    jnz map_failed
    mov rcx, [rip+image_handle]
    mov rdx, [rip+map_key]
    mov rax, [rip+services]
    firmware 232                  # ExitBootServices
    test rax, rax
    jz native_start
    dec ebx
    jnz map_retry
map_failed:
    mov byte ptr [rip+lab_mode],0
    # Boot services can be partially shut down after an exit attempt.
    # Do not use any console protocol after that attempt.
    cmp ebx, 3
    jne halt
    lea rsi, [rip+map_message]
    mov edx, OFFSET map_message_len
    call write_all
    jmp run_shell
native_start:
    cli
    cld
    mov byte ptr [rip+native_mode], 1
    lea rdi,[rip+memory_map]
    mov rsi,[rip+map_size]
    mov rdx,[rip+desc_size]
    mov ecx,[rip+desc_version]
    device_call memory_start
    call serial_init
    cmp byte ptr [rip+lab_mode],0
    je ready_tty
    device_call devices_init
ready_tty:
    mov al, 12
    call put_byte
    jmp run_shell

# The lab supports one trusted app. Only execute the bytes when they match
# this build, including its ABI, and the containing PE section is in bounds.
native_snake:
    lea rdi, [rip+game_buffer]
    mov esi, 1048576
    device_call devices_read_game
    cmp eax, 64
    jb .no_native_storage
    lea rsi, [rip+game_buffer]
    mov ecx, [rsi+60]
    mov edx, eax
    sub edx, 24
    cmp ecx, edx
    ja .no_native_storage
    lea rdx, [rsi+rcx]
    cmp dword ptr [rdx], 0x4550
    jne .no_native_storage
    movzx edi, word ptr [rdx+20]
    lea ecx, [rcx+rdi+24]
    movzx r8d, word ptr [rdx+6]
.scan_app:
    test r8d,r8d
    jz .no_native_storage
    lea edx,[rcx+40]
    cmp edx,eax
    ja .no_native_storage
    cmp dword ptr [rsi+rcx],0x7070612e
    je .check_app
    mov ecx,edx
    dec r8d
    jmp .scan_app
.check_app:
    mov edx,[rsi+rcx+20]
    cmp edx,eax
    ja .no_native_storage
    sub eax,edx
    cmp eax, OFFSET native_length
    jb .no_native_storage
    cmp dword ptr [rsi+rcx+16], OFFSET native_length
    jb .no_native_storage
    add rsi,rdx
    lea rdi,[rip+native_reference]
    mov ecx, OFFSET native_length
    repe cmpsb
    jne .no_native_storage
    # Execute the verified, read-only text mapping. The disk buffer is data.
    lea r15,[rip+native_console]
    call native_reference
    jmp run_shell

.pushsection .data
.align 8
native_console: .quad read_byte,put_byte,write_all,print_int
.popsection
.pushsection .app,"ax"
native_reference: .incbin "build/usb/native.bin"
.equ native_length, .-native_reference
.popsection

native_gamefile:
    lea rdi, [rip+game_buffer]
    mov esi, 1048576
    device_call devices_read_game
    test eax,eax
    jz .no_native_storage
    call print_int
    jmp run_shell
native_storage_check:
    device_call devices_storage_test
    test eax, eax
    jz .no_native_storage
    lea rsi, [rip+storage_device_ok]
    mov edx, OFFSET storage_device_ok_len
    call write_all
    jmp run_shell
native_list_root:
    xor edx, edx
    jmp native_list_dir
native_list_efi:
    mov edx, 1
    jmp native_list_dir
native_list_games:
    mov edx, 2
native_list_dir:
    lea rdi, [rip+native_list_buffer]
    mov esi, 2048
    device_call devices_list_dir
    cmp eax, -2
    je .empty_list
    test eax, eax
    jle .no_native_storage
    lea rsi, [rip+native_list_buffer]
    mov edx, eax
    call write_all
    jmp run_shell
.empty_list:
    lea rsi, [rip+list_empty]
    mov edx, OFFSET list_empty_len
    call write_all
    jmp run_shell
.no_native_storage:
    lea rsi, [rip+storage_device_error]
    mov edx, OFFSET storage_device_error_len
    call write_all
    jmp run_shell

read_byte:
    cmp byte ptr [rip+native_mode], 0
    jne native_read
    cmp rax, -1
    je read_key
    test rax, rax
    js input_error
    cmp rax, 2147483647
    jg input_error
    mov [rip+timeout_remaining], rax
read_timed_key:
    mov rcx, [rip+console_in]
    mov rax, rcx
    lea rdx, [rip+key]
    firmware 8                    # ReadKeyStroke
    test rax, rax
    jz timed_got_key
    mov rdx, 0x8000000000000006    # EFI_NOT_READY
    cmp rax, rdx
    jne input_error
    cmp qword ptr [rip+timeout_remaining], 0
    je timed_out
    mov ecx, 1000                  # Stall for one millisecond
    mov rax, [rip+services]
    firmware 248                  # Stall
    test rax, rax
    jnz input_error
    dec qword ptr [rip+timeout_remaining]
    jmp read_timed_key
read_key:
    mov rcx, [rip+console_in]
    mov rax, rcx
    lea rdx, [rip+key]
    firmware 8                    # ReadKeyStroke
    test rax, rax
    jz got_key
    mov rdx, 0x8000000000000006    # EFI_NOT_READY
    cmp rax, rdx
    jne input_error
    mov ecx, 1
    mov rdx, [rip+console_in]
    add rdx, 16
    lea r8, [rip+event_index]
    mov rax, [rip+services]
    firmware 96
    test rax, rax
    jz read_key
input_error:
    mov rax, -1
    ret
got_key:
    movzx eax, word ptr [rip+key+2]
    test eax, eax
    jz read_key
    ret
timed_got_key:
    movzx eax, word ptr [rip+key+2]
    test eax, eax
    jnz timed_return
    cmp qword ptr [rip+timeout_remaining], 0
    je timed_out
    mov ecx, 1000
    mov rax, [rip+services]
    firmware 248
    test rax, rax
    jnz input_error
    dec qword ptr [rip+timeout_remaining]
    jmp read_timed_key
timed_out:
    mov rax, -2
timed_return:
    ret

write_all:
    test rdx, rdx
    jz 2f
1:  lodsb
    push rdx
    push rsi
    call put_byte
    pop rsi
    pop rdx
    dec rdx
    jnz 1b
2:  ret
put_byte:
    cmp al, 10
    jne output
    mov al, 13
    call output
    mov al, 10
output:
    cmp byte ptr [rip+native_mode], 0
    jne native_out
    mov rcx, [rip+console_out]
    cmp al, 12
    je clear
    movzx eax, al
    mov [rip+wide], eax
    lea rdx, [rip+wide]
    mov rax, rcx
    firmware 8                    # OutputString
    ret
clear:
    mov rax, rcx
    firmware 48
    ret
bounds_error:
division_error:
    lea rsi, [rip+panic]
    mov edx, OFFSET panic_len
    call write_all
    xor edi, edi
    jmp finish
.section .rodata
map_message: .ascii "Falha no mapa de memoria UEFI.\n"
.equ map_message_len, .-map_message
storage_device_ok: .ascii "USB Mass Storage nativo: FAT32 gravado e relido.\n"
.equ storage_device_ok_len, .-storage_device_ok
storage_device_error: .ascii "USB Mass Storage nativo indisponivel.\n"
.equ storage_device_error_len, .-storage_device_error
panic: .ascii "Kernel: indice invalido ou divisao por zero.\n"
.equ panic_len, .-panic
.text
.include "kernel/print.s"
.include "kernel/console.s"
.include "kernel/screen.s"
.include "kernel/storage.s"
