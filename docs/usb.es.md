# Latter USB · UEFI x86-64

Medio experimental sin firma. Pruebe primero en QEMU. Secure Boot puede rechazarlo. Sin BIOS heredado, UEFI de 32 bits ni arranque ARM.

## Compilación y contenido

En el repositorio, con el checkout hermano del lenguaje llamado `latter`, ejecute `make usb`. El archivo `build/usb/Latter-USB.zip` contiene:

- `EFI/BOOT/BOOTX64.EFI` (consola y kernel), `EFI/GAMES/SNAKE.EFI`.
- `latter-uefi.img`: imagen bruta MBR/FAT32 de 64 MiB, sectores de 512 bytes.
- `README.md`, `LEIA-ME.md`, `LEE-ME.md` y `SHA256SUMS`.

Extraiga ZIP y ejecute `sha256sum -c SHA256SUMS` en la carpeta. La imagen es una alternativa de medio, no un archivo para copiar junto a EFI.

## VM primero (recomendado)

Use firmware OVMF x86-64 correspondiente. Con firmware combinado:

```sh
make qemu-usb OVMF=/ruta/OVMF.4m.fd
```

Para controladores nativos, use laboratorio i440FX **desechable** con par CODE/VARS correspondiente:

```sh
make qemu-lab OVMF=/ruta/OVMF_CODE.fd OVMF_VARS=/ruta/OVMF_VARS.fd
```

Escriba `help`, `status`, `ls EFI/GAMES`, `storage` y `snake` en UEFI. WASD juega, Q sale. Solo en VM lab, use `lab`, después `usb`, `net`, `ping`, `storage`, `gamefile`, `snake`, `ram`, `ramtest`, `rom`, `rtc`, `lspci`, `ctest`, `sched`, `display` y `dgtest`. `vmtest` e `inttest` son experimentos lab opcionales. Si falla teclado, use serie (115200 8N1); reinicie si se bloquea. `halt` detiene CPU. `storage` modifica imagen; use copia desechable.

`make test-image-32g` genera/comprueba imagen dispersa de ~30 GB; `make qemu-usb-32g OVMF=/ruta/OVMF.4m.fd` abre esa imagen. Para lab, use `USB_IMAGE=build/usb/latter-uefi-32g.img` en el comando. `QEMU_RAM=1G` cambia 256M. `make test` ejecuta pruebas host; `make test-native-snake` y `make test-native-runtime` requieren par CODE/VARS y QEMU.

## Medio físico (no validado)

1. Use una memoria USB FAT32 vacía separada y haga copia de los datos importantes. Nunca use la partición EFI del equipo.
2. Extraiga ZIP y copie solo carpeta EFI a la raíz, dejando `EFI/BOOT/BOOTX64.EFI` en esa ruta. Si EFI existe, use otra memoria.
3. Expulse y seleccione la entrada UEFI del USB en el menú temporal de arranque.
4. En `latter>`, use `help`, `status`, `echo hola`, `ls`, `snake` y `exit`. Use `storage` solo en medio desechable. Permanezca en UEFI si depende de teclado USB: tras `boot`, solo se espera PS/2 y serie. Nunca use `lab` en hardware físico.

Restaurar imagen bruta en un dispositivo **sobrescribe tabla de particiones y datos**. Compruebe dispositivo y capacidad; copiar .img como archivo normal no prepara medio arrancable. Aquí no se incluye comando destructivo.

## Referencia

La [wiki técnica](https://github.com/edwardzerov2/letter-os/blob/main/wiki/es/Home.md) contiene todos los comandos, límites de controladores, parámetros de compilación e interfaces de runtime.
