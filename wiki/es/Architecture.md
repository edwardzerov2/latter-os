# Arquitectura y arranque

[← Referencia](Home.md) · [English](../Architecture.md) | [Português](../pt/Architecture.md) | Español

## Entrada y modos

- `kernel/kernel.ltr`: intérprete de comandos TTY escrito en Latter, con `Dear Kernel,`. Mailman emite ensamblador; el sistema proporciona `kernel/platform.s`.
- `efi_main`: entrada de la aplicación EFI PE/COFF (ABI Microsoft x64). Conserva el estado del firmware, registra sus datos, desactiva el watchdog y ejecuta la consola.
- `boot` y `lab`: obtienen el mapa final de memoria UEFI y llaman a ExitBootServices (hasta tres intentos). El mismo binario continúa en modo nativo con pila de kernel de 1 MiB. `lab` también inicializa los controladores PCI experimentales; `boot` normal no. No se vuelve a UEFI tras una transición exitosa.
- El C nativo usa System V x86-64, freestanding, código independiente de posición sin libc, red zone, SIMD ni coma flotante. El adaptador en ensamblador conecta las convenciones de llamada.
- Los códigos de retorno de la consola son internos, no estados de procesos Linux. `42` solicita boot, `43` solicita lab y los demás seleccionan rutinas nativas o del firmware.

## Árbol de fuentes

| Ruta | Responsabilidad |
| --- | --- |
| `kernel/` | Transición EFI, consola, framebuffer, almacenamiento por firmware e integración de dispositivos |
| `drivers/` | PCI, RTC CMOS, UHCI, E1000, bloques, FAT32 y asignación de páginas |
| `runtime/` | Memoria dinámica, cadenas, tareas, experimentos de paginación/IDT, gráficos y adaptador de juegos |
| `apps/` | Disposición plana de aplicación nativa y trampolines de consola |
| `tools/` | Generación de imagen FAT32 y ZIP |
| `tests/` | Pruebas en host, firmware simulado y comprobaciones opcionales en QEMU |

El compilador se mantiene en el [repositorio Letter](https://github.com/edwardzerov2/letter). No se implementa arranque BIOS heredado, UEFI de 32 bits ni ARM64. Secure Boot puede rechazar los binarios sin firma.
