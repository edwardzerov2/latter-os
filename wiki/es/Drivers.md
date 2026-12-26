# Controladores y contratos de hardware

[← Referencia](Home.md) · [English](../Drivers.md) | [Português](../pt/Drivers.md) | Español

## Perfil de hardware lab

Solo `lab` opcional en QEMU i440FX/PIIX3: configuración PCI bus 00, DMA con mapeo identidad por debajo de 4 GiB, sin IOMMU, una CPU y sondeo. No garantiza compatibilidad física.

| Componente | Contrato actual |
| --- | --- |
| PCI | Búsqueda en configuración del bus 00, sin recorrer puentes |
| UHCI (8086:7020) | Puerto 1 teclado HID boot, puerto 2 Mass Storage Bulk-Only; sin hubs, xHCI ni reconexión |
| E1000 (8086:100e) | IP fija 10.0.2.15/24, puerta de enlace 10.0.2.2, ARP y eco ICMP fijo; sin DHCP, DNS, TCP, Wi-Fi ni cliente de internet |
| RTC CMOS | Solo lectura, HH:MM:SS, dos muestras iguales en hasta ocho intentos |
| COM1 / PS/2 | Serie por sondeo y entrada del conjunto 1 traducida en boot nativo y lab |

## Interfaz C

Las siguientes funciones son internas y experimentales; no constituyen una ABI externa estable de controladores.

| Función | Contrato |
| --- | --- |
| `void devices_init(void)` | Inicializa dispositivos lab compatibles si coincide la plataforma. |
| `int devices_poll(void)` | Sondea Ethernet y USB; byte de teclado o 0. |
| `int devices_usb(void)` | 1 si teclado boot configurado, si no 0. |
| `int devices_link(void)` | 1 si enlace E1000 activo, si no 0. |
| `int devices_ping(void)` | 0 no disponible; 1 sin ARP; 2 sin eco; 3 respuesta ICMP. |
| `void devices_wait_tick(void)` | Espera intervalo PIT de un milisegundo. |
| `unsigned game_frame(void)` | FRNUM UHCI módulo 2048, 0 sin controlador. |
| `int game_keyboard(u8 *state)` | Copia estado HID de 8 bytes; NULL solo consulta. 1 listo, 0 no disponible. |
| `int devices_rtc(u8 *out, u32 capacity)` | Escribe 9 bytes con salto de línea, devuelve 9 o 0. |
| `int devices_lspci(u8 *out, u32 capacity)` | 23 bytes por fila (bus:slot.function VID:PID clase/subclase); bytes escritos, -1 sin espacio. |
| `int devices_storage_test(void)` | Escribe y verifica archivo demo en raíz; 1/0. |
| `int devices_read_game(u8 *buffer, u32 capacity)` | Lee Snake EFI, verifica MZ; bytes o 0. |
| `int devices_list_dir(u8 *buffer, u32 capacity, u32 depth)` | 0=raíz, 1=EFI, 2=EFI/GAMES; bytes, -1 error, -2 resultado vacío, 0 no disponible antes del acceso. |
