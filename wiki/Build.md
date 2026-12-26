# Build parameters and tests

[← Reference](Home.md) · English | [Português](pt/Build.md) | [Español](es/Build.md)

Host requirements: Linux x86-64, GCC, GNU Make, Python 3, GNU as and ld (i386pep emulation in `ld -V`), sha256sum. QEMU and matching x86-64 OVMF are optional for integration checks. The current Makefile has some literal `../latter` references; the documented clone layout is required even when overriding LATTERC.

```sh
git clone https://github.com/edwardzerov2/letter.git latter
git clone https://github.com/edwardzerov2/letter-os.git
cd letter-os
make test
make usb
```

The EFI link uses `-mi386pep --image-base 0x400000 --subsystem 10 --entry efi_main`, relocations enabled, timestamp omitted. The flat native app uses `apps/flat.ld`. Do not use physical drives for automated testing. See the USB guide for media steps.

## Make targets

| Target | Effect |
| --- | --- |
| `all / usb (default)` | Build EFI binaries, FAT32 image and ZIP. |
| `compiler` | Ensure Mailman exists; build stage1 if missing. |
| `test / test-usb` | Build and run host firmware, storage, driver, memory, graphics and runtime tests. |
| `test-runtime` | Run heap, tasks and memory-structure tests in host. |
| `test-image-32g` | Build and validate sparse 28,610 MiB disk image (~30 GB). |
| `qemu-usb` | Open q35, xHCI USB storage, serial, no network. |
| `qemu-usb-32g` | Same firmware path with the large image. |
| `qemu-lab` | Open i440FX/PIIX3 VM with UHCI keyboard/disk and E1000. |
| `test-native-snake` | QEMU serial integration check of native Snake exit. |
| `test-native-runtime` | QEMU serial integration check of native diagnostics. |
| `check-dg-api` | Compile platform adapter against external DoomGeneric headers only. |
| `clean` | Remove local build directory. |

## Parameters

| Variable | Default | Meaning |
| --- | --- | --- |
| `LATTER_DIR` | `../latter` | Language checkout; keep sibling named latter because some rules use literal paths. |
| `LATTERC` | `$(LATTER_DIR)/build/stage1` | Executable reading source from stdin and emitting Kernel Assembly to stdout. |
| `PYTHON` | `python3` | Python interpreter for disk and packaging scripts. |
| `CC` | `cc` | Host x86-64 C compiler (GNU Make default; GCC recommended). |
| `USB_IMAGE` | `build/usb/latter-uefi.img` | Raw disk used by qemu-usb, qemu-lab and native test scripts. |
| `QEMU_RAM` | `256M` | VM RAM; e.g. 1G. |
| `OVMF` | `(unset)` | Combined x86-64 firmware for qemu-usb; CODE file for lab/native tests. |
| `OVMF_VARS` | `(unset)` | Matching writable-variable template; lab copies it temporarily. |
| `DG_INCLUDE` | `(unset)` | Directory containing doomgeneric.h and doomkeys.h. |

[USB guide](../docs/usb.md)
