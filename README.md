# Latter OS

English | [Português](README.pt.md) | [Español](README.es.md)

Experimental x86-64 operating system with UEFI boot. The terminal is written in Latter; low-level code uses x86-64 Assembly and freestanding C. The [Mailman compiler](https://github.com/edwardzerov2/letter) is maintained separately.

## Build and verify

Host requirements: Linux x86-64, GCC, GNU Make, Python 3, GNU as and ld (i386pep emulation in `ld -V`), sha256sum. QEMU and matching x86-64 OVMF are optional for integration checks. The current Makefile has some literal `../latter` references; the documented clone layout is required even when overriding LATTERC.

```sh
git clone https://github.com/edwardzerov2/letter.git latter
git clone https://github.com/edwardzerov2/letter-os.git
cd letter-os
make test
make usb
```

The EFI link uses `-mi386pep --image-base 0x400000 --subsystem 10 --entry efi_main`, relocations enabled, timestamp omitted. The flat native app uses `apps/flat.ld`. Do not use physical drives for automated testing. See the USB guide for media steps.

## Documentation

- [Technical wiki](wiki/Home.md)
- [Console commands and keys](wiki/Console.md)
- [USB boot and QEMU](docs/usb.md)
- [Roadmap and validation](wiki/Roadmap.md)

**Experimental:** `make test` verifies host behavior, not physical boot. Use `lab` only in the disposable QEMU VM. English is canonical; Portuguese (pt) and Spanish (es) are documentation translations. Console messages remain as implemented; translated diagnostics are not implemented.
