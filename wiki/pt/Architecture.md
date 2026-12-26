# Arquitetura e boot

[← Referência](Home.md) · [English](../Architecture.md) | Português | [Español](../es/Architecture.md)

## Entrada e modos

- `kernel/kernel.ltr`: interpretador de comandos TTY escrito em Latter, com `Dear Kernel,`. Mailman emite Assembly; o sistema fornece `kernel/platform.s`.
- `efi_main`: entrada da aplicação EFI PE/COFF (ABI Microsoft x64). Preserva o estado do firmware, registra informações do firmware, desativa o watchdog e executa o terminal.
- `boot` e `lab`: obtêm o mapa final de memória UEFI e chamam ExitBootServices (até três tentativas). O mesmo binário segue em modo nativo com pilha de kernel de 1 MiB. `lab` também inicia os drivers PCI experimentais; `boot` normal não. Não há retorno ao UEFI após a transição bem-sucedida.
- O C nativo usa System V x86-64, freestanding, código independente de posição, sem libc, red zone, SIMD ou ponto flutuante. O adaptador Assembly conecta as convenções de chamada.
- Os códigos de retorno do terminal são internos, não status de processos Linux. `42` solicita boot, `43` solicita lab e os demais selecionam rotinas nativas ou de firmware.

## Árvore de fontes

| Caminho | Responsabilidade |
| --- | --- |
| `kernel/` | Transição EFI, terminal, console, framebuffer, armazenamento via firmware e integração dos drivers |
| `drivers/` | PCI, RTC CMOS, UHCI, E1000, bloco, FAT32 e alocação de páginas |
| `runtime/` | Heap, strings, tarefas, experimentos de paginação/IDT, gráficos e adaptador de jogos |
| `apps/` | Layout de aplicação nativa plana e trampolins de console |
| `tools/` | Geração de imagem FAT32 e ZIP |
| `tests/` | Testes no host, firmware simulado e verificações opcionais no QEMU |

O compilador é mantido no [repositório Letter](https://github.com/edwardzerov2/letter). Não há boot BIOS legado, UEFI de 32 bits nem ARM64 implementado. O Secure Boot pode recusar os binários não assinados.
