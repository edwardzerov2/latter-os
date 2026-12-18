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
