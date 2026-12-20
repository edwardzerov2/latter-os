.intel_syntax noprefix
.section .rodata
.align 4
loaded_image_guid:
    .long 0x5b1b31a1
    .short 0x9562,0x11d2
    .byte 0x8e,0x3f,0x00,0xa0,0xc9,0x69,0x72,0x3b
simple_fs_guid:
    .long 0x964e5b22
    .short 0x6459,0x11d2
    .byte 0x8e,0x39,0x00,0xa0,0xc9,0x69,0x72,0x3b
snake_path:
    .short 92,69,70,73,92,71,65,77,69,83,92,83,78,65,75,69,46,69,70,73,0
data_path:
    .short 92,76,65,84,84,69,82,46,68,65,84,0
efi_dir_path:
    .short 92,69,70,73,0
games_dir_path:
    .short 92,69,70,73,92,71,65,77,69,83,0
data_record: .ascii "Latter OS storage OK.\n"
.equ data_record_len, .-data_record
open_error: .ascii "Nao foi possivel abrir EFI/GAMES/SNAKE.EFI.\n"
.equ open_error_len, .-open_error
load_error: .ascii "O firmware nao conseguiu carregar SNAKE.EFI.\n"
.equ load_error_len, .-load_error
start_error: .ascii "O jogo encerrou com erro.\n"
.equ start_error_len, .-start_error
storage_ok: .ascii "Armazenamento: gravado e relido.\n"
.equ storage_ok_len, .-storage_ok
storage_error: .ascii "Falha ao gravar ou reler EFI/LATTER.DAT.\n"
.equ storage_error_len, .-storage_error
list_error: .ascii "Falha ao listar o diretorio FAT32.\n"
.equ list_error_len, .-list_error
list_empty: .ascii "Diretorio vazio.\n"
.equ list_empty_len, .-list_empty

.bss
.align 8
loaded_image: .skip 8
file_system: .skip 8
volume_root: .skip 8
game_file: .skip 8
game_image: .skip 8
game_size: .skip 8
game_status: .skip 8
data_size: .skip 8
.align 16
game_buffer: .skip 1048576
data_readback: .skip 64
.align 8
list_size: .skip 8
list_info: .skip 512
list_name: .skip 256
list_count: .skip 8
list_path: .skip 8
list_dir: .skip 8

.text
# Read EFI_FILE_INFO records from the boot volume's root directory.
firmware_list_root:
    mov qword ptr [rip+list_path], 0
    jmp firmware_list_begin
firmware_list_efi:
    lea rax, [rip+efi_dir_path]
    mov [rip+list_path], rax
    jmp firmware_list_begin
firmware_list_games:
    lea rax, [rip+games_dir_path]
    mov [rip+list_path], rax
firmware_list_begin:
    push r12
    push r13
    push r14
    push r15
    mov qword ptr [rip+loaded_image], 0
    mov qword ptr [rip+file_system], 0
    mov qword ptr [rip+volume_root], 0
    mov qword ptr [rip+list_dir], 0
    mov qword ptr [rip+list_count], 0
    mov rcx, [rip+image_handle]
    lea rdx, [rip+loaded_image_guid]
    lea r8, [rip+loaded_image]
    mov rax, [rip+services]
    firmware 152
    test rax, rax
    jnz .failed
    mov rax, [rip+loaded_image]
    test rax, rax
    jz .failed
    mov rcx, [rax+24]
    lea rdx, [rip+simple_fs_guid]
    lea r8, [rip+file_system]
    mov rax, [rip+services]
    firmware 152
    test rax, rax
    jnz .failed
    mov rax, [rip+file_system]
    test rax, rax
    jz .failed
    mov rcx, rax
    lea rdx, [rip+volume_root]
    firmware 8
    test rax, rax
    jnz .failed
    mov rax, [rip+list_path]
    test rax, rax
    jz .use_root
    mov rcx, [rip+volume_root]
    lea rdx, [rip+list_dir]
    mov r8, rax
    mov r9d, 1
    xor r10d, r10d
    mov rax, rcx
    firmware 8
    test rax, rax
    jnz .failed
    jmp .next
.use_root:
    mov rax, [rip+volume_root]
    mov [rip+list_dir], rax
.next:
    mov qword ptr [rip+list_size], 512
    mov rcx, [rip+list_dir]
    lea rdx, [rip+list_size]
    lea r8, [rip+list_info]
    mov rax, rcx
    firmware 32
    test rax, rax
    jnz .failed
    mov r13, [rip+list_size]
    test r13, r13
    jz .done
    cmp r13, 82
    jb .failed
    cmp r13, 512
    ja .failed
    sub r13, 80
    shr r13, 1
    lea r14, [rip+list_info+80]
    lea r15, [rip+list_name]
    xor r12d, r12d
.name:
    cmp r12, r13
    jae .failed
    cmp r12, 254
    jae .failed
    movzx eax, word ptr [r14+r12*2]
    test eax, eax
    jz .print
    cmp eax, 32
    jb .replace
    cmp eax, 126
    jbe .append
.replace:
    mov al, '?'
.append:
    mov [r15+r12], al
    inc r12
    jmp .name
.print:
    mov rax, [rip+list_info+72]
    test al, 16
    jz .newline
    mov byte ptr [r15+r12], '/'
    inc r12
.newline:
    mov byte ptr [r15+r12], 10
    inc r12
    mov rsi, r15
    mov rdx, r12
    call write_all
    inc qword ptr [rip+list_count]
    jmp .next
.done:
    mov rcx, [rip+list_dir]
    cmp rcx, [rip+volume_root]
    je .close_root
    mov rax, rcx
    firmware 16
.close_root:
    mov rcx, [rip+volume_root]
    mov rax, rcx
    firmware 16
    mov qword ptr [rip+volume_root], 0
    cmp qword ptr [rip+list_count], 0
    jne .return
    lea rsi, [rip+list_empty]
    mov edx, OFFSET list_empty_len
    call write_all
.return:
    pop r15
    pop r14
    pop r13
    pop r12
    jmp run_shell
.failed:
    mov rcx, [rip+list_dir]
    test rcx, rcx
    jz .close_failed_root
    cmp rcx, [rip+volume_root]
    je .close_failed_root
    mov rax, rcx
    firmware 16
.close_failed_root:
    mov rcx, [rip+volume_root]
    test rcx, rcx
    jz .message
    mov rax, rcx
    firmware 16
    mov qword ptr [rip+volume_root], 0
.message:
    lea rsi, [rip+list_error]
    mov edx, OFFSET list_error_len
    call write_all
    jmp .return

# Load the game from the FAT volume that contains this EFI application.
launch_snake:
    mov rcx, [rip+image_handle]
    lea rdx, [rip+loaded_image_guid]
    lea r8, [rip+loaded_image]
    mov rax, [rip+services]
    firmware 152                  # HandleProtocol(LoadedImage)
    test rax, rax
    jnz .open_failed
    mov rax, [rip+loaded_image]
    test rax, rax
    jz .open_failed
    mov rcx, [rax+24]             # EFI_LOADED_IMAGE_PROTOCOL.DeviceHandle
    lea rdx, [rip+simple_fs_guid]
    lea r8, [rip+file_system]
    mov rax, [rip+services]
    firmware 152                  # HandleProtocol(SimpleFileSystem)
    test rax, rax
    jnz .open_failed
    mov rax, [rip+file_system]
    test rax, rax
    jz .open_failed

    mov rcx, [rip+file_system]
    lea rdx, [rip+volume_root]
    mov rax, [rip+file_system]
    firmware 8                    # OpenVolume
    test rax, rax
    jnz .open_failed
    mov rax, [rip+volume_root]
    test rax, rax
    jz .open_failed

    mov rcx, [rip+volume_root]
    lea rdx, [rip+game_file]
    lea r8, [rip+snake_path]
    mov r9d, 1                    # EFI_FILE_MODE_READ
    xor r10d, r10d
    mov rax, [rip+volume_root]
    firmware 8                    # EFI_FILE_PROTOCOL.Open
    test rax, rax
    jnz .open_failed
    mov rax, [rip+game_file]
    test rax, rax
    jz .open_failed

    mov qword ptr [rip+game_size], 1048576
    mov rcx, [rip+game_file]
    lea rdx, [rip+game_size]
    lea r8, [rip+game_buffer]
    mov rax, [rip+game_file]
    firmware 32                   # EFI_FILE_PROTOCOL.Read
    test rax, rax
    jnz .read_failed
    cmp qword ptr [rip+game_size], 0
    je .read_failed
    cmp qword ptr [rip+game_size], 1048576
    jae .read_failed

    mov rcx, [rip+game_file]
    mov rax, [rip+game_file]
    firmware 16                   # EFI_FILE_PROTOCOL.Close
    mov qword ptr [rip+game_file], 0
    mov rcx, [rip+volume_root]
    mov rax, [rip+volume_root]
    firmware 16
    mov qword ptr [rip+volume_root], 0

    xor ecx, ecx                  # BootPolicy = FALSE
    mov rdx, [rip+image_handle]
    xor r8d, r8d                  # source buffer is in memory
    lea r9, [rip+game_buffer]
    mov r10, [rip+game_size]
    lea r11, [rip+game_image]
    mov rax, [rip+services]
    firmware 200                  # LoadImage
    test rax, rax
    jnz .load_failed
    mov rax, [rip+game_image]
    test rax, rax
    jz .load_failed

    mov rcx, [rip+game_image]
    xor edx, edx                  # ExitDataSize = NULL
    xor r8d, r8d                  # ExitData = NULL
    mov rax, [rip+services]
    firmware 208                  # StartImage
    mov [rip+game_status], rax
    mov rcx, [rip+game_image]
    mov rax, [rip+services]
    firmware 224                  # UnloadImage
    cmp qword ptr [rip+game_status], 0
    jne .start_failed
    ret

.read_failed:
    mov rcx, [rip+game_file]
    mov rax, [rip+game_file]
    firmware 16
    mov qword ptr [rip+game_file], 0
.open_failed:
    mov rcx, [rip+volume_root]
    test rcx, rcx
    jz .open_message
    mov rax, rcx
    firmware 16
    mov qword ptr [rip+volume_root], 0
.open_message:
    lea rsi, [rip+open_error]
    mov edx, OFFSET open_error_len
    call write_all
    ret
.load_failed:
    lea rsi, [rip+load_error]
    mov edx, OFFSET load_error_len
    call write_all
    ret
.start_failed:
    lea rsi, [rip+start_error]
    mov edx, OFFSET start_error_len
    call write_all
    ret

# Write a small record to the boot volume, flush it, and verify the bytes.
storage_roundtrip:
    mov qword ptr [rip+loaded_image], 0
    mov qword ptr [rip+file_system], 0
    mov qword ptr [rip+volume_root], 0
    mov qword ptr [rip+game_file], 0
    mov rcx, [rip+image_handle]
    lea rdx, [rip+loaded_image_guid]
    lea r8, [rip+loaded_image]
    mov rax, [rip+services]
    firmware 152
    test rax, rax
    jnz .storage_failed
    mov rax, [rip+loaded_image]
    test rax, rax
    jz .storage_failed
    mov rcx, [rax+24]
    lea rdx, [rip+simple_fs_guid]
    lea r8, [rip+file_system]
    mov rax, [rip+services]
    firmware 152
    test rax, rax
    jnz .storage_failed
    mov rcx, [rip+file_system]
    lea rdx, [rip+volume_root]
    mov rax, [rip+file_system]
    firmware 8
    test rax, rax
    jnz .storage_failed

    mov rcx, [rip+volume_root]
    lea rdx, [rip+game_file]
    lea r8, [rip+data_path]
    mov r9, 0x8000000000000003   # CREATE | WRITE | READ
    mov r10d, 0x20               # EFI_FILE_ARCHIVE
    mov rax, [rip+volume_root]
    firmware 8
    test rax, rax
    jnz .storage_failed
    mov qword ptr [rip+data_size], data_record_len
    mov rcx, [rip+game_file]
    lea rdx, [rip+data_size]
    lea r8, [rip+data_record]
    mov rax, [rip+game_file]
    firmware 40                  # EFI_FILE_PROTOCOL.Write
    test rax, rax
    jnz .storage_failed
    cmp qword ptr [rip+data_size], data_record_len
    jne .storage_failed
    mov rcx, [rip+game_file]
    mov rax, [rip+game_file]
    firmware 80                  # EFI_FILE_PROTOCOL.Flush
    test rax, rax
    jnz .storage_failed
    mov rcx, [rip+game_file]
    xor edx, edx
    mov rax, [rip+game_file]
    firmware 56                  # SetPosition(0)
    test rax, rax
    jnz .storage_failed
    mov qword ptr [rip+data_size], data_record_len
    mov rcx, [rip+game_file]
    lea rdx, [rip+data_size]
    lea r8, [rip+data_readback]
    mov rax, [rip+game_file]
    firmware 32                  # EFI_FILE_PROTOCOL.Read
    test rax, rax
    jnz .storage_failed
    cmp qword ptr [rip+data_size], data_record_len
    jne .storage_failed
    lea rsi, [rip+data_record]
    lea rdi, [rip+data_readback]
    mov ecx, data_record_len
    repe cmpsb
    jne .storage_failed
    mov rcx, [rip+game_file]
    mov rax, [rip+game_file]
    firmware 16
    mov qword ptr [rip+game_file], 0
    mov rcx, [rip+volume_root]
    mov rax, [rip+volume_root]
    firmware 16
    mov qword ptr [rip+volume_root], 0
    lea rsi, [rip+storage_ok]
    mov edx, OFFSET storage_ok_len
    call write_all
    ret
.storage_failed:
    mov rcx, [rip+game_file]
    test rcx, rcx
    jz .storage_close_root
    mov rax, rcx
    firmware 16
    mov qword ptr [rip+game_file], 0
.storage_close_root:
    mov rcx, [rip+volume_root]
    test rcx, rcx
    jz .storage_message
    mov rax, rcx
    firmware 16
    mov qword ptr [rip+volume_root], 0
.storage_message:
    lea rsi, [rip+storage_error]
    mov edx, OFFSET storage_error_len
    call write_all
    ret
