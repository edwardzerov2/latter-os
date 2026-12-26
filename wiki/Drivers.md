# Drivers and hardware contracts

[← Reference](Home.md) · English | [Português](pt/Drivers.md) | [Español](es/Drivers.md)

## Lab hardware profile

Only opt-in `lab` on QEMU i440FX/PIIX3: PCI configuration bus 00, identity-mapped DMA below 4 GiB, no IOMMU, one CPU and polling. No physical-machine compatibility claim.

| Component | Current contract |
| --- | --- |
| PCI | Config-space scan on bus 00 only, no bridge traversal |
| UHCI (8086:7020) | Port 1 HID boot keyboard, port 2 Mass Storage Bulk-Only; no hubs, xHCI or reconnection |
| E1000 (8086:100e) | Static 10.0.2.15/24, gateway 10.0.2.2, ARP and fixed ICMP echo; no DHCP, DNS, TCP, Wi-Fi or internet client |
| CMOS RTC | Read-only, HH:MM:SS, two matching samples within eight tries |
| COM1 / PS/2 | Polling serial and translated set-1 input in native boot and lab |

## C interface

The following are internal, experimental functions; not a stable external driver ABI.

| Function | Contract |
| --- | --- |
| `void devices_init(void)` | Initialize supported lab devices if platform matches. |
| `int devices_poll(void)` | Poll Ethernet and USB; keyboard byte or 0. |
| `int devices_usb(void)` | 1 when boot keyboard configured, otherwise 0. |
| `int devices_link(void)` | 1 if E1000 link up, otherwise 0. |
| `int devices_ping(void)` | 0 unavailable; 1 no ARP; 2 no echo; 3 ICMP reply. |
| `void devices_wait_tick(void)` | Wait one PIT millisecond interval. |
| `unsigned game_frame(void)` | UHCI FRNUM modulo 2048, 0 without controller. |
| `int game_keyboard(u8 *state)` | Copy 8-byte HID snapshot; NULL only checks readiness. 1 ready, 0 unavailable. |
| `int devices_rtc(u8 *out, u32 capacity)` | Write 9 bytes including newline, return 9 or 0. |
| `int devices_lspci(u8 *out, u32 capacity)` | 23 bytes per row (bus:slot.function VID:PID class/subclass); bytes written, -1 if no room. |
| `int devices_storage_test(void)` | Write and verify root demo file; 1/0. |
| `int devices_read_game(u8 *buffer, u32 capacity)` | Read Snake EFI, validate MZ; byte count or 0. |
| `int devices_list_dir(u8 *buffer, u32 capacity, u32 depth)` | 0=root, 1=EFI, 2=EFI/GAMES; byte count, -1 error, -2 empty result, 0 unavailable before access. |
