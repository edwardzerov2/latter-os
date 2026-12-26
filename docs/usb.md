# Latter USB · x86-64 UEFI

Experimental, unsigned boot media. Test in QEMU first. Secure Boot may reject it. No legacy BIOS, 32-bit UEFI or ARM boot.

## Build and contents

From the repository, with the sibling language checkout named `latter`, run `make usb`. The archive `build/usb/Latter-USB.zip` includes:

- `EFI/BOOT/BOOTX64.EFI` (shell and kernel), `EFI/GAMES/SNAKE.EFI`.
- `latter-uefi.img`: 64 MiB raw MBR/FAT32 image, 512-byte sectors.
- `README.md`, `LEIA-ME.md`, `LEE-ME.md` and `SHA256SUMS`.

Extract the ZIP and run `sha256sum -c SHA256SUMS` in its directory. The images are alternative media layouts, not files to copy alongside EFI.

## VM first (recommended)

Use matching x86-64 OVMF firmware files. With combined firmware:

```sh
make qemu-usb OVMF=/path/to/OVMF.4m.fd
```

For native drivers, use the **disposable** i440FX lab with a matching CODE/VARS pair:

```sh
make qemu-lab OVMF=/path/to/OVMF_CODE.fd OVMF_VARS=/path/to/OVMF_VARS.fd
```

Type `help`, `status`, `ls EFI/GAMES`, `storage` and `snake` in UEFI. WASD plays, Q quits. In the lab VM only, use `lab`, then `usb`, `net`, `ping`, `storage`, `gamefile`, `snake`, `ram`, `ramtest`, `rom`, `rtc`, `lspci`, `ctest`, `sched`, `display` and `dgtest`. `vmtest` and `inttest` are opt-in lab experiments. If keyboard fails, use serial (115200 8N1); restart if a test hangs. `halt` stops the CPU. `storage` changes the disk image; use only a disposable copy.

`make test-image-32g` builds/checks a sparse ~30 GB image; `make qemu-usb-32g OVMF=/path/to/OVMF.4m.fd` opens it. For lab, use `USB_IMAGE=build/usb/latter-uefi-32g.img` in the lab command. `QEMU_RAM=1G` overrides 256M. `make test` runs host tests; `make test-native-snake` and `make test-native-runtime` require the CODE/VARS pair and QEMU.

## Physical media (unverified)

1. Use a separate empty FAT32 USB stick and back up any important data. Never use the computer's EFI partition.
2. Extract the archive and copy only the EFI folder to the stick root, leaving `EFI/BOOT/BOOTX64.EFI` as shown. If EFI already exists, use another stick.
3. Eject and select the USB UEFI entry in the temporary boot menu.
4. At `latter>`, use `help`, `status`, `echo hello`, `ls`, `snake`, and `exit`. Only use `storage` on expendable media. Leave the console in UEFI mode if relying on USB input: after `boot`, only PS/2 and serial are expected. Never use `lab` on physical hardware.

Restoring the raw image to a drive **overwrites partition table and data**. Verify the device and capacity; copying .img as a normal file does not prepare a bootable stick. No destructive command is supplied here.

## Further reference

[Technical wiki](https://github.com/edwardzerov2/letter-os/blob/main/wiki/Home.md) contains every console command, driver limits, build parameter and runtime interface.
