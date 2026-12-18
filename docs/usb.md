# Latter USB · UEFI x86-64

O pacote inicia uma aplicação EFI com um terminal interativo e um kernel experimental opcional. O código não instala nada no computador e não contém rotinas de gravação em disco. Não há persistência entre reinícios. O binário é experimental, não assinado e destinado a um PC de teste. Firmware com Secure Boot ativo pode recusá-lo. Não há suporte a BIOS legado, UEFI de 32 bits ou ARM.

## Teste com teclado USB

1. Use um pendrive vazio, já formatado em FAT32. Guarde uma cópia de qualquer conteúdo importante antes de preparar a mídia. Não use a partição EFI do computador.
2. Extraia o ZIP em uma pasta. Copie somente a pasta **EFI** para a raiz do pendrive. O caminho deve ficar **EFI/BOOT/BOOTX64.EFI**. Se já houver uma pasta EFI, preserve-a e use outra mídia.
3. Ejete o pendrive, reinicie e escolha a entrada UEFI correspondente ao dispositivo no menu temporário de inicialização.
4. Ao ver `latter>`, digite `help`, `status` e `echo ola`. Use Backspace para apagar um caractere e Ctrl+U para limpar a linha caso o firmware repasse essa combinação. Use `exit` para devolver o controle ao firmware.

O console usa ASCII e aceita até 128 caracteres por linha. Digite os comandos em minúsculas. O firmware controla o vídeo e a entrada USB nessa fase.

## Kernel nativo opcional

**Se só tiver teclado USB, fique no console UEFI.** O comando `boot` encerra os serviços de inicialização do firmware e inicia o kernel no mesmo binário. Depois da transição não há retorno ao console UEFI. Sem entrada compatível, será necessário reiniciar o PC.

| Comando | Efeito |
| --- | --- |
| `help` | Lista os comandos disponíveis no modo atual |
| `status` | Mostra se o firmware ou o kernel controla o terminal |
| `echo texto` | Repete os bytes ASCII da mensagem |
| `clear` | Limpa a tela e reapresenta o cabeçalho |
| `about` | Identifica o projeto |
| `exit` | Retorna ao firmware, apenas no modo UEFI |
| `boot` | Entra no kernel nativo, apenas no modo UEFI |
| `halt` | Para a CPU no modo nativo. Não desliga a alimentação |

O modo nativo usa a memória de vídeo já configurada pelo GOP para desenhar uma grade de 80 por 25 caracteres em RGB ou BGR de 32 bits, com resolução mínima de 640 por 400. Também envia a saída para COM1 em 115200 8N1. A entrada consulta COM1 e um controlador PS/2 com códigos traduzidos do conjunto 1, em teclado US. Sem framebuffer compatível, a saída nativa depende da serial. O kernel usa a memória e os mapeamentos existentes no momento da transição. Ele não tem driver USB próprio, multitarefa, tratamento geral de interrupções, sistema de arquivos ou terminais POSIX.

## Alternativa com imagem de disco

`latter-uefi.img` é uma imagem bruta de 64 MiB com tabela MBR, partição EFI de tipo EF e FAT32. A imagem pressupõe setores lógicos de 512 bytes. Também pode ser aberta em uma máquina virtual UEFI. Para gravar com uma ferramenta de restauração de imagens, verifique o modelo e a capacidade do pendrive de destino. **Restaurar a imagem substitui as partições e os dados desse dispositivo.** Copiar o arquivo .img como arquivo comum não prepara a mídia.

O arquivo SHA256SUMS permite verificar o conteúdo extraído com `sha256sum -c SHA256SUMS` na pasta do ZIP.

## Compilar e verificar no repositório

São necessários o compilador da Latter com suporte a Dear Kernel, GNU Make, Python 3, GNU as e GNU ld com emulação i386pep. Confira a lista de emulações com `ld -V`. O teste do host usa ainda um compilador C para o simulador de firmware. O executável EFI contém código de Latter e Assembly, sem libc ou chamadas de sistema Linux.

```sh
make usb
make test-usb
```

O alvo `Dear Kernel,` aceita `Native()` para consultar o modo, `Ask()` bloqueante, `Put`, `Say` e retorno para o controlador do terminal. Não aceita importação Math nem leitura com tempo de espera. O código 42 solicita a transição de UEFI para o kernel. O Makefile chama o compilador externo e monta o resultado com os drivers locais deste repositório. Consulte o README para configurar LATTER_DIR ou LATTERC.

O teste local percorre as cadeias FAT, compara o binário e carrega o PE em endereço diferente da base preferida. O simulador de Linux x86-64 fornece serviços UEFI e simula portas e framebuffer. Só execute o teste com o binário produzido a partir de fontes confiáveis. Ele não valida a inicialização em firmware real.

Para um teste com QEMU e OVMF instalados, aponte OVMF para o firmware x86-64 disponível na máquina. Exemplo para um caminho possível no Arch:

```sh
make qemu-usb OVMF=/usr/share/edk2/x64/OVMF_CODE.4m.fd
```

Use a janela gráfica durante a fase UEFI. Após `boot`, confira a janela gráfica e a serial no terminal que iniciou o QEMU.
