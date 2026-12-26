# Latter OS

[English](README.md) | [Português](README.pt.md) | Español

Sistema operativo experimental x86-64 con arranque UEFI. La consola está escrita en Latter; el código de bajo nivel usa ensamblador x86-64 y C freestanding. El [compilador Mailman](https://github.com/edwardzerov2/letter) se mantiene por separado.

## Compilar y verificar

Requisitos del host: Linux x86-64, GCC, GNU Make, Python 3, GNU as y ld (emulación i386pep en `ld -V`), sha256sum. QEMU y OVMF x86-64 correspondiente son opcionales para integración. El Makefile actual tiene referencias literales a `../latter`; mantenga la estructura indicada incluso al cambiar LATTERC.

```sh
git clone https://github.com/edwardzerov2/letter.git latter
git clone https://github.com/edwardzerov2/letter-os.git
cd letter-os
make test
make usb
```

El enlace EFI usa `-mi386pep --image-base 0x400000 --subsystem 10 --entry efi_main`, con reubicaciones habilitadas y sin marca de tiempo. La aplicación nativa plana usa `apps/flat.ld`. No use unidades físicas en pruebas automatizadas. Consulte la guía USB para preparar el medio.

## Documentación

- [Wiki técnica](wiki/es/Home.md)
- [Comandos y teclas](wiki/es/Console.md)
- [Arranque USB y QEMU](docs/usb.es.md)
- [Hoja de ruta y validación](wiki/es/Roadmap.md)

**Experimental:** `make test` comprueba comportamiento en host, no arranque físico. Use `lab` solo en VM QEMU desechable. Inglés es la referencia principal; portugués (pt) y español (es) son traducciones de documentación. Mensajes de consola siguen como están implementados; diagnósticos traducidos no implementados.
