# Parâmetros de build e testes

[← Referência](Home.md) · [English](../Build.md) | Português | [Español](../es/Build.md)

Requisitos do host: Linux x86-64, GCC, GNU Make, Python 3, GNU as e ld (emulação i386pep em `ld -V`), sha256sum. QEMU e OVMF x86-64 correspondente são opcionais para integração. O Makefile atual possui referências literais a `../latter`; mantenha a estrutura abaixo mesmo ao alterar LATTERC.

```sh
git clone https://github.com/edwardzerov2/letter.git latter
git clone https://github.com/edwardzerov2/letter-os.git
cd letter-os
make test
make usb
```

O link EFI usa `-mi386pep --image-base 0x400000 --subsystem 10 --entry efi_main`, com relocação habilitada e sem timestamp. A aplicação nativa plana usa `apps/flat.ld`. Não use discos físicos em testes automatizados. Consulte o guia USB para preparar mídia.

## Alvos Make

| Alvo | Efeito |
| --- | --- |
| `all / usb (default)` | Gera binários EFI, imagem FAT32 e ZIP. |
| `compiler` | Confere Mailman; compila stage1 se ausente. |
| `test / test-usb` | Compila e executa testes de firmware, armazenamento, drivers, memória, gráficos e runtime no host. |
| `test-runtime` | Executa testes de heap, tarefas e estruturas de memória no host. |
| `test-image-32g` | Gera e valida imagem esparsa de 28.610 MiB (~30 GB). |
| `qemu-usb` | Abre q35, armazenamento USB xHCI, serial, sem rede. |
| `qemu-usb-32g` | Mesmo caminho de firmware com imagem maior. |
| `qemu-lab` | Abre VM i440FX/PIIX3 com teclado/disco UHCI e E1000. |
| `test-native-snake` | Verifica integração Snake nativo e saída por serial no QEMU. |
| `test-native-runtime` | Verifica diagnósticos nativos via serial no QEMU. |
| `check-dg-api` | Compila apenas adaptador contra cabeçalhos externos DoomGeneric. |
| `clean` | Remove diretório build local. |

## Parâmetros

| Variável | Padrão | Significado |
| --- | --- | --- |
| `LATTER_DIR` | `../latter` | Checkout da linguagem; mantenha irmão chamado latter, pois regras usam caminhos literais. |
| `LATTERC` | `$(LATTER_DIR)/build/stage1` | Executável que lê fonte de stdin e emite Assembly Kernel em stdout. |
| `PYTHON` | `python3` | Interpretador Python para disco e pacote. |
| `CC` | `cc` | Compilador C x86-64 no host (padrão GNU Make; GCC recomendado). |
| `USB_IMAGE` | `build/usb/latter-uefi.img` | Disco bruto usado por qemu-usb, qemu-lab e testes nativos. |
| `QEMU_RAM` | `256M` | RAM da VM; ex.: 1G. |
| `OVMF` | `(unset)` | Firmware x86-64 combinado para qemu-usb; arquivo CODE para lab/testes nativos. |
| `OVMF_VARS` | `(unset)` | Modelo de variáveis correspondente; lab faz cópia temporária. |
| `DG_INCLUDE` | `(unset)` | Diretório com doomgeneric.h e doomkeys.h. |

[Guia USB](../../docs/usb.pt.md)
