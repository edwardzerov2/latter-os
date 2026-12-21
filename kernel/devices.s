# Boundary between Latter assembly and freestanding System V C.
.macro device_call fn
    push rbp
    mov rbp, rsp
    and rsp, -16
    call \fn
    mov rsp, rbp
    pop rbp
.endm
.macro notice name, msg
    .pushsection .rodata
.Lmsg\@: .ascii "\msg"
    .equ .Llen\@, .-.Lmsg\@
    .popsection
\name:
    lea rsi, [rip+.Lmsg\@]
    mov edx, OFFSET .Llen\@
    call write_all
    mov al, 10
    call put_byte
    jmp run_shell
.endm
query_device:
    cmp edi, 44
    je net_info
    cmp edi, 45
    je usb_info
    device_call devices_ping
    cmp eax, 3
    je pong
    cmp eax, 2
    je no_echo
    cmp eax, 1
    je no_arp
    jmp no_net
net_info:
    device_call devices_link
    test eax,eax
    jnz link_up
    jmp no_net
usb_info:
    device_call devices_usb
    test eax,eax
    jnz hid_up
    jmp no_usb
notice pong, "10.0.2.2: resposta ICMP"
notice no_arp, "10.0.2.2: sem resposta ARP"
notice no_echo, "10.0.2.2: ARP ok, sem resposta ICMP"
notice link_up, "E1000 | link ativo | 10.0.2.15/24"
notice no_net, "E1000 indisponivel ou sem link"
notice hid_up, "UHCI | teclado HID configurado"
notice no_usb, "UHCI | teclado indisponivel"

.pushsection .bss
pc_buffer: .skip 5888    # 256 PCI functions * 23 bytes
.popsection
pc_query:
    cmp byte ptr [rip+lab_mode],0
    je pc_lab_only
    cmp edi,58
    lea rdi,[rip+pc_buffer]
    mov esi,5888
    jne .pc_list
    device_call devices_rtc
    jmp .pc_output
.pc_list:
    device_call devices_lspci
.pc_output:
    test eax,eax
    jle pc_unavailable
    mov edx,eax
    lea rsi,[rip+pc_buffer]
    call write_all
    jmp run_shell
notice pc_lab_only, "Use o modo lab para rtc e lspci."
notice pc_unavailable, "Dispositivo indisponivel."

runtime_query:
    cmp edi,63
    je .libtest
    cmp edi,64
    je .schedtest
    cmp byte ptr [rip+lab_mode],0
    je runtime_lab
    cmp edi,65
    je .vmtest
    cmp edi,66
    jne halt
    device_call interrupt_check
    test eax,eax
    jz runtime_failed
    jmp interrupt_ok
.vmtest:
    device_call vm_check
    test eax,eax
    jz runtime_failed
    jmp vm_ok
.libtest:
    device_call libc_check
    test eax,eax
    jz runtime_failed
    jmp lib_ok
.schedtest:
    device_call task_check
    test eax,eax
    jz runtime_failed
    jmp sched_ok
notice runtime_lab, "Requer lab."
notice runtime_failed, "Teste falhou ou recurso indisponivel."
notice interrupt_ok, "INT F1 OK"
notice vm_ok, "VM alias OK"
notice lib_ok, "C heap OK"
notice sched_ok, "Scheduler OK"
