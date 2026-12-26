# Latter USB · UEFI x86-64

Mídia experimental não assinada. Teste primeiro no QEMU. O Secure Boot pode recusá-la. Sem BIOS legado, UEFI 32 bits ou boot ARM.

## Build e conteúdo

No repositório, com checkout irmão da linguagem chamado `latter`, rode `make usb`. O arquivo `build/usb/Latter-USB.zip` contém:

- `EFI/BOOT/BOOTX64.EFI` (terminal e kernel), `EFI/GAMES/SNAKE.EFI`.
- `latter-uefi.img`: imagem bruta MBR/FAT32 de 64 MiB, setores de 512 bytes.
- `README.md`, `LEIA-ME.md`, `LEE-ME.md` e `SHA256SUMS`.

Extraia o ZIP e rode `sha256sum -c SHA256SUMS` na pasta. A imagem é uma alternativa de mídia, não um arquivo para copiar junto à EFI.

## VM primeiro (recomendado)

Use firmware OVMF x86-64 correspondente. Com firmware combinado:

```sh
make qemu-usb OVMF=/caminho/OVMF.4m.fd
```

Para drivers nativos, use laboratório i440FX **descartável**, com par CODE/VARS correspondente:

```sh
make qemu-lab OVMF=/caminho/OVMF_CODE.fd OVMF_VARS=/caminho/OVMF_VARS.fd
```

Digite `help`, `status`, `ls EFI/GAMES`, `storage` e `snake` no UEFI. WASD joga, Q sai. Só na VM lab, use `lab`, depois `usb`, `net`, `ping`, `storage`, `gamefile`, `snake`, `ram`, `ramtest`, `rom`, `rtc`, `lspci`, `ctest`, `sched`, `display` e `dgtest`. `vmtest` e `inttest` são experimentos lab opcionais. Caso falhe o teclado, use serial (115200 8N1); reinicie se travar. `halt` para a CPU. `storage` altera a imagem; use uma cópia descartável.

`make test-image-32g` gera/verifica imagem esparsa de ~30 GB; `make qemu-usb-32g OVMF=/caminho/OVMF.4m.fd` abre a imagem. Para lab, use `USB_IMAGE=build/usb/latter-uefi-32g.img` no comando. `QEMU_RAM=1G` altera 256M. `make test` roda testes no host; `make test-native-snake` e `make test-native-runtime` exigem par CODE/VARS e QEMU.

## Mídia física (não validada)

1. Use pendrive FAT32 vazio separado e guarde cópia de dados importantes. Nunca use a partição EFI do computador.
2. Extraia o ZIP e copie apenas a pasta EFI para a raiz do pendrive, deixando `EFI/BOOT/BOOTX64.EFI` nesse caminho. Se EFI existir, use outro pendrive.
3. Ejete e selecione a entrada UEFI do USB no menu temporário de boot.
4. No `latter>`, use `help`, `status`, `echo ola`, `ls`, `snake` e `exit`. Use `storage` apenas em mídia descartável. Fique em UEFI se depende de teclado USB: após `boot`, só se espera PS/2 e serial. Nunca use `lab` em hardware físico.

Restaurar imagem bruta em um dispositivo **sobrescreve tabela de partições e dados**. Confira o dispositivo e capacidade; copiar .img como arquivo comum não prepara mídia bootável. Não há comando destrutivo neste guia.

## Referência

A [wiki técnica](https://github.com/edwardzerov2/letter-os/blob/main/wiki/pt/Home.md) contém todos os comandos do terminal, limites dos drivers, parâmetros de build e interfaces de runtime.
