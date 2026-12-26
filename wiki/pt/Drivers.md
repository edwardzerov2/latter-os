# Drivers e contratos de hardware

[← Referência](Home.md) · [English](../Drivers.md) | Português | [Español](../es/Drivers.md)

## Perfil de hardware lab

Somente `lab` opcional em QEMU i440FX/PIIX3: configuração PCI barramento 00, DMA com identidade abaixo de 4 GiB, sem IOMMU, uma CPU e polling. Não garante compatibilidade com máquinas físicas.

| Componente | Contrato atual |
| --- | --- |
| PCI | Busca no espaço de configuração do barramento 00, sem atravessar pontes |
| UHCI (8086:7020) | Porta 1 teclado HID boot, porta 2 Mass Storage Bulk-Only; sem hubs, xHCI ou reconexão |
| E1000 (8086:100e) | IP fixo 10.0.2.15/24, gateway 10.0.2.2, ARP e eco ICMP fixo; sem DHCP, DNS, TCP, Wi-Fi ou cliente internet |
| RTC CMOS | Somente leitura, HH:MM:SS, duas amostras iguais em até oito tentativas |
| COM1 / PS/2 | Serial por polling e entrada conjunto 1 traduzida em boot nativo e lab |

## Interface C

As funções abaixo são internas e experimentais; não são uma ABI externa estável de drivers.

| Função | Contrato |
| --- | --- |
| `void devices_init(void)` | Inicia dispositivos lab compatíveis se a plataforma corresponder. |
| `int devices_poll(void)` | Consulta Ethernet e USB; byte do teclado ou 0. |
| `int devices_usb(void)` | 1 se teclado boot configurado, senão 0. |
| `int devices_link(void)` | 1 se link E1000 ativo, senão 0. |
| `int devices_ping(void)` | 0 indisponível; 1 sem ARP; 2 sem eco; 3 resposta ICMP. |
| `void devices_wait_tick(void)` | Espera intervalo PIT de um milissegundo. |
| `unsigned game_frame(void)` | FRNUM UHCI módulo 2048, 0 sem controlador. |
| `int game_keyboard(u8 *state)` | Copia snapshot HID de 8 bytes; NULL só consulta. 1 pronto, 0 indisponível. |
| `int devices_rtc(u8 *out, u32 capacity)` | Escreve 9 bytes com quebra de linha, retorna 9 ou 0. |
| `int devices_lspci(u8 *out, u32 capacity)` | 23 bytes por linha (bus:slot.function VID:PID classe/subclasse); bytes escritos, -1 se faltar espaço. |
| `int devices_storage_test(void)` | Grava e verifica arquivo demo na raiz; 1/0. |
| `int devices_read_game(u8 *buffer, u32 capacity)` | Lê Snake EFI, verifica MZ; bytes ou 0. |
| `int devices_list_dir(u8 *buffer, u32 capacity, u32 depth)` | 0=raiz, 1=EFI, 2=EFI/GAMES; bytes, -1 erro, -2 resultado vazio, 0 indisponível antes do acesso. |
