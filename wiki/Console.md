# Console commands and keys

[← Reference](Home.md) · English | [Português](pt/Console.md) | [Español](es/Console.md)

| Command | Mode | Effect |
| --- | --- | --- |
| `help` | UEFI / native | List commands. |
| `echo TEXT` | UEFI / native | Print the text following the first space. |
| `clear` | UEFI / native | Clear and redraw the banner. |
| `about` | UEFI / native | Identify the project. |
| `status` | UEFI / native | Report firmware or native polling mode. |
| `fetch` | UEFI / native | Show architecture, language, console and storage mode. |
| `ls` | UEFI / lab | List the root directory. |
| `ls EFI` | UEFI / lab | List EFI. |
| `ls EFI/GAMES` | UEFI / lab | List EFI/GAMES. |
| `boot` | UEFI | Exit Boot Services; start native kernel without lab drivers. |
| `lab` | UEFI | Exit Boot Services; initialize the QEMU lab drivers. |
| `exit` | UEFI | Return to firmware. |
| `halt` | boot / lab | Halt CPU; does not power off. |
| `net` | lab | Report E1000 link. |
| `usb` | lab | Report HID keyboard status. |
| `ping` | lab | Test only QEMU gateway 10.0.2.2 (ARP + ICMP). |
| `snake` | UEFI / lab | Run packaged Snake (WASD, Q to quit). |
| `storage` | UEFI / lab | Write and reread a demo file; modifies the volume. |
| `gamefile` | lab | Load SNAKE.EFI, check MZ, print byte count. |
| `keytest` | boot / lab | Wait 500 ms; print byte or timeout. |
| `rtc` | lab | Read CMOS clock in HH:MM:SS, no timezone conversion. |
| `lspci` | lab | List bus 00 PCI functions with IDs and class. |
| `ram` | boot / lab | Report conventional RAM, free allocator KiB and pages. |
| `rom` | boot / lab | Report firmware vendor/revision, UEFI version and runtime RAM. |
| `ramtest` | boot / lab | Allocate, verify and free one 4 KiB page. |
| `ctest` | boot / lab | Test heap and memory operations. |
| `sched` | boot / lab | Test cooperative task ordering. |
| `vmtest` | lab | Temporary page-table alias experiment. |
| `inttest` | lab | Temporary IDT software interrupt test. |
| `display` | boot / lab | Open GOP graphics demo; I toggles panel, Q/Esc exits. |
| `dgtest` | lab | Run the DoomGeneric platform diagnostic (not Doom). |

Commands are lowercase and ASCII; the line holds at most 128 printable characters. Only `echo` and `ls` accept arguments; the latter accepts only the three forms above, with case-sensitive path names. Native driver commands may be recognized after `boot` but will be unavailable without lab devices. `lab` is for a disposable VM only.

| Key | Effect |
| --- | --- |
| Enter / LF | Submit line (CRLF is handled once) |
| Backspace / DEL | Erase last byte |
| Ctrl+U | Erase entire line if passed through by input device |
| WASD / Q | Snake directions / quit |
| I / Q / Esc | Toggle display panel / return to console |
| Arrows, Ctrl, Shift, Space | Raw USB HID diagnostic; Q/Esc exits |

UEFI input depends on firmware. Native input polls COM1 and US-layout PS/2 set-1 keys, plus the UHCI HID boot keyboard in lab. Serial output is 115200 8N1. `Ask()` waits; `Ask(ms)` waits for the specified milliseconds, using firmware timer or PIT polling; timeout returns -2. `Native()` indicates native mode; `Say` and `Put` write to the active console. See the [language reference](https://github.com/edwardzerov2/letter/blob/main/wiki/Home.md) for syntax; Math imports are not available to this target.
