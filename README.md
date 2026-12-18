# Latter OS

Sistema experimental x86-64 com inicialização UEFI. O [terminal](kernel/kernel.ltr) é escrito em Latter. A entrada EFI, a transição para o kernel, o vídeo e os dispositivos usam Assembly x86-64.

O [compilador Mailman](https://github.com/edwardzerov2/latter) é uma dependência externa. Este repositório mantém o código do sistema e gera o pacote de pendrive.

## Compilar no Linux x86-64

Use GNU Make, Python 3 e GNU binutils com suporte a `i386pep` em `ld -V`. O teste de firmware também exige um compilador C. Partindo de uma pasta que ainda não contém nenhum dos dois projetos, com acesso aos repositórios privados:

```sh
git clone git@github.com:edwardzerov2/latter.git
git clone git@github.com:edwardzerov2/latter-os.git
cd latter-os
make test
```

Na ausência de `../latter/build/stage1`, o Makefile executa `make stage1` no projeto da linguagem. Para gerar somente o pacote, use `make usb`.

| Situação | Comando |
| --- | --- |
| Linguagem em outra pasta | `make test LATTER_DIR="$HOME/src/latter"` |
| Mailman já compilado | `make test LATTERC=/caminho/para/build/stage2` |
| Limpar os artefatos do sistema | `make clean` |

A versão de referência da linguagem é [05254b5](https://github.com/edwardzerov2/latter/commit/05254b5c01a862f15bcf8d9a91efacbba2d15555). O compilador escolhido precisa ler a fonte de stdin e emitir Assembly em stdout para o alvo `Dear Kernel,`.

## Inicialização

O arquivo `build/usb/Latter-USB.zip` contém a pasta EFI, a imagem FAT32 de 64 MiB, o guia e as somas SHA-256. Veja o [guia do pendrive](docs/usb.md) antes de usar a mídia.

O console inicial aceita teclado pelo firmware. Experimente `help`, `status` e `echo ola`. **Se você só tem teclado USB, permaneça no console UEFI.** O comando `boot` encerra os serviços do firmware. O kernel nativo recebe teclas por PS/2 ou COM1 e usa framebuffer GOP ou serial para saída.

## Verificação

`make test` percorre a partição FAT32 e compara o executável EFI da imagem com o binário local. Depois executa o PE com serviços de firmware, portas e vídeo simulados. Os testes rodam em Linux x86-64. Para testar com QEMU e OVMF, consulte o guia. O boot em hardware físico ainda precisa de confirmação.
