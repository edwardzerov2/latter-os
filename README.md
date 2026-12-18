# Latter OS

Sistema experimental x86-64 com inicialização UEFI. O [terminal](kernel/kernel.ltr) é escrito em Latter. A entrada EFI, a transição para o kernel, o vídeo, PS/2 e COM1 usam Assembly x86-64. Os drivers experimentais de Ethernet e USB usam C freestanding, sem libc.

O [compilador Mailman](https://github.com/edwardzerov2/latter) é uma dependência externa. Este repositório mantém o código do sistema e gera o pacote de pendrive.

## Compilar no Linux x86-64

Use GCC para x86-64, GNU Make, Python 3 e GNU binutils com suporte a `i386pep` em `ld -V`. Partindo de uma pasta que ainda não contém nenhum dos dois projetos, com acesso aos repositórios privados:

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

## Laboratório de rede e teclado USB

O modo opcional `lab` ativa o suporte PCI, E1000 e UHCI depois de sair dos serviços UEFI. **Use só na VM de teste.** O comando `boot` preserva o modo anterior. Nenhum driver externo foi incorporado. O código inicial está em [drivers](drivers/).

```sh
make qemu-lab OVMF=/caminho/OVMF_CODE.fd OVMF_VARS=/caminho/OVMF_VARS.fd
```

Use arquivos CODE e VARS correspondentes da mesma versão do OVMF para x86-64. O alvo faz uma cópia descartável das variáveis. Veja [instruções e limites](docs/usb.md). A suíte `make test` verifica os modelos dos dois dispositivos e o caminho completo do binário EFI em um simulador local. O funcionamento em QEMU e em hardware físico ainda precisa de confirmação.
