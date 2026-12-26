# Architecture and boot

[← Reference](Home.md) · English | [Português](pt/Architecture.md) | [Español](es/Architecture.md)

## Entry and modes

- `kernel/kernel.ltr`: TTY command parser written in Latter, using `Dear Kernel,`. Mailman emits Assembly; the OS supplies `kernel/platform.s`.
- `efi_main`: PE/COFF EFI application entry point (Microsoft x64 ABI). It saves firmware state, snapshots firmware information, disables the watchdog and runs the shell.
- `boot` and `lab`: obtain the final UEFI memory map and call ExitBootServices (up to three attempts). The same binary continues in native mode on a 1 MiB kernel stack. `lab` additionally initializes the experimental PCI drivers; ordinary `boot` does not. No return to UEFI after a successful transition.
- Native C uses System V x86-64, freestanding, position-independent code without libc, red zone, SIMD or floating point. The assembly adapter bridges the calling conventions.
- The native shell dispatches its return codes internally; these are not Linux process exit statuses. `42` requests boot, `43` requests lab, and other codes select native or firmware routines.

## Source tree

| Path | Responsibility |
| --- | --- |
| `kernel/` | EFI handoff, shell, console, framebuffer, firmware storage, device glue |
| `drivers/` | PCI, CMOS RTC, UHCI, E1000, block, FAT32, page allocation |
| `runtime/` | Heap, strings, tasks, paging/IDT experiments, graphics and game adapter |
| `apps/` | Flat native application layout and console trampolines |
| `tools/` | FAT32 disk image and ZIP generation |
| `tests/` | Host tests, simulated firmware and optional QEMU checks |

The language compiler is maintained in the [Letter repository](https://github.com/edwardzerov2/letter). No legacy BIOS, 32-bit UEFI or ARM64 boot is implemented. Secure Boot may reject the unsigned binaries.
