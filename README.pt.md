# Latter OS

[English](README.md) | Português | [Español](README.es.md)

Sistema operacional experimental x86-64 com boot UEFI. O terminal é escrito em Latter; o código de baixo nível usa Assembly x86-64 e C freestanding. O [compilador Mailman](https://github.com/edwardzerov2/letter) é mantido separadamente.

## Compilar e verificar

Requisitos do host: Linux x86-64, GCC, GNU Make, Python 3, GNU as e ld (emulação i386pep em `ld -V`), sha256sum. QEMU e OVMF x86-64 correspondente são opcionais para integração. O Makefile atual possui referências literais a `../latter`; mantenha a estrutura abaixo mesmo ao alterar LATTERC.

```sh
git clone https://github.com/edwardzerov2/letter.git latter
git clone https://github.com/edwardzerov2/letter-os.git
cd letter-os
make test
make usb
```

O link EFI usa `-mi386pep --image-base 0x400000 --subsystem 10 --entry efi_main`, com relocação habilitada e sem timestamp. A aplicação nativa plana usa `apps/flat.ld`. Não use discos físicos em testes automatizados. Consulte o guia USB para preparar mídia.

## Documentação

- [Wiki técnica](wiki/pt/Home.md)
- [Comandos e teclas](wiki/pt/Console.md)
- [Boot USB e QEMU](docs/usb.pt.md)
- [Roadmap e validação](wiki/pt/Roadmap.md)

**Experimental:** `make test` verifica comportamento no host, não boot físico. Use `lab` apenas na VM QEMU descartável. Inglês é a referência principal; português (pt) e espanhol (es) são traduções da documentação. Mensagens do console permanecem como implementadas; diagnósticos traduzidos não foram implementados.
