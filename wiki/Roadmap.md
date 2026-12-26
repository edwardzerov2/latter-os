# Roadmap and validation

[← Reference](Home.md) · English | [Português](pt/Roadmap.md) | [Español](es/Roadmap.md)

## Status and next steps

| Area | Current state | Next milestone |
| --- | --- | --- |
| Boot and console | x86-64 UEFI and native polling shell implemented | Validate on more firmware/VMs; physical boot remains unconfirmed |
| Drivers | Lab PCI, UHCI HID/USB storage, E1000, RTC | Broader safe controller support (not implemented), no physical lab |
| Filesystem | Block abstraction, FAT32 8.3 read/list, demo write | General create/close/reopen/read/update/delete, safe allocation and errors |
| Apps | Packaged Snake, native embedded matching copy | General validated loader and stable application contract |
| Runtime | Page allocator, small heap, cooperative tasks; isolated VM/IDT experiments | Permanent paging and error handling, stronger runtime |
| Graphics | GOP console/demo, DoomGeneric adapter diagnostic | Engine integration, asset loading, input/audio and larger heap |
| Volume organization | Single MBR FAT32 EFI volume | Separate system/data and preserve saves across updates |
| ARM64 | Not implemented in OS | First establish architecture-specific boot, memory and device contracts; language cross-target is separate |
| Localization | English documentation canonical; pt/es translations | Console message catalog, stable command tokens, translated help and diagnostics; no locale selector yet |

The original roadmap progressed from boot/console (stage 0), lab keyboard/storage (1), block abstraction (2), generic files/directories (3), native Snake (4), to volume organization (5). Listing and reading now exist; arbitrary writes and general loading do not.

## Verification boundary

Host tests cover generated disk geometry and EFI bytes, relocated PE with simulated firmware/ports, HID and ICMP models, FAT chains, memory, runtime, screen and gamefile. Historical roadmap reported QEMU lab runs with small and large images. These are not proof of physical hardware compatibility. Optional current QEMU scripts exercise native Snake and runtime over serial; rerun them before claiming a new integration result.

Each stage should be executable and tested. Never automate physical media changes. The language's ARM64 backend and native bootstrap do not establish an ARM64 OS boot.
