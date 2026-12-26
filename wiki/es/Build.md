# Parámetros de compilación y pruebas

[← Referencia](Home.md) · [English](../Build.md) | [Português](../pt/Build.md) | Español

Requisitos del host: Linux x86-64, GCC, GNU Make, Python 3, GNU as y ld (emulación i386pep en `ld -V`), sha256sum. QEMU y OVMF x86-64 correspondiente son opcionales para integración. El Makefile actual tiene referencias literales a `../latter`; mantenga la estructura indicada incluso al cambiar LATTERC.

```sh
git clone https://github.com/edwardzerov2/letter.git latter
git clone https://github.com/edwardzerov2/letter-os.git
cd letter-os
make test
make usb
```

El enlace EFI usa `-mi386pep --image-base 0x400000 --subsystem 10 --entry efi_main`, con reubicaciones habilitadas y sin marca de tiempo. La aplicación nativa plana usa `apps/flat.ld`. No use unidades físicas en pruebas automatizadas. Consulte la guía USB para preparar el medio.

## Objetivos Make

| Objetivo | Efecto |
| --- | --- |
| `all / usb (default)` | Genera binarios EFI, imagen FAT32 y ZIP. |
| `compiler` | Comprueba Mailman; compila stage1 si falta. |
| `test / test-usb` | Compila y ejecuta pruebas de firmware, almacenamiento, controladores, memoria, gráficos y runtime en host. |
| `test-runtime` | Ejecuta pruebas de heap, tareas y estructuras de memoria en host. |
| `test-image-32g` | Genera y valida imagen dispersa de 28.610 MiB (~30 GB). |
| `qemu-usb` | Abre q35, almacenamiento USB xHCI, serie, sin red. |
| `qemu-usb-32g` | Misma vía de firmware con imagen grande. |
| `qemu-lab` | Abre VM i440FX/PIIX3 con teclado/disco UHCI y E1000. |
| `test-native-snake` | Comprueba integración y salida de Snake nativo por serie en QEMU. |
| `test-native-runtime` | Comprueba diagnósticos nativos por serie en QEMU. |
| `check-dg-api` | Compila solo adaptador con cabeceras externas DoomGeneric. |
| `clean` | Elimina directorio build local. |

## Parámetros

| Variable | Predeterminado | Significado |
| --- | --- | --- |
| `LATTER_DIR` | `../latter` | Checkout del lenguaje; mantenga el directorio hermano latter, algunas reglas usan rutas literales. |
| `LATTERC` | `$(LATTER_DIR)/build/stage1` | Ejecutable que lee fuente de stdin y emite ensamblador Kernel en stdout. |
| `PYTHON` | `python3` | Intérprete Python para disco y paquete. |
| `CC` | `cc` | Compilador C x86-64 en host (predeterminado GNU Make; GCC recomendado). |
| `USB_IMAGE` | `build/usb/latter-uefi.img` | Disco bruto usado por qemu-usb, qemu-lab y pruebas nativas. |
| `QEMU_RAM` | `256M` | RAM de VM; p. ej. 1G. |
| `OVMF` | `(unset)` | Firmware x86-64 combinado para qemu-usb; archivo CODE para lab/pruebas nativas. |
| `OVMF_VARS` | `(unset)` | Plantilla de variables correspondiente; lab realiza copia temporal. |
| `DG_INCLUDE` | `(unset)` | Directorio con doomgeneric.h y doomkeys.h. |

[Guía USB](../../docs/usb.es.md)
