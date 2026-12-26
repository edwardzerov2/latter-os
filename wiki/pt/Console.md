# Comandos e teclas do console

[← Referência](Home.md) · [English](../Console.md) | Português | [Español](../es/Console.md)

| Comando | Modo | Efeito |
| --- | --- | --- |
| `help` | UEFI / nativo | Lista comandos. |
| `echo TEXT` | UEFI / nativo | Imprime o texto após o primeiro espaço. |
| `clear` | UEFI / nativo | Limpa e redesenha o cabeçalho. |
| `about` | UEFI / nativo | Identifica o projeto. |
| `status` | UEFI / nativo | Mostra modo de firmware ou polling nativo. |
| `fetch` | UEFI / nativo | Mostra arquitetura, linguagem, console e modo de armazenamento. |
| `ls` | UEFI / lab | Lista o diretório raiz. |
| `ls EFI` | UEFI / lab | Lista EFI. |
| `ls EFI/GAMES` | UEFI / lab | Lista EFI/GAMES. |
| `boot` | UEFI | Encerra Boot Services; inicia kernel sem drivers lab. |
| `lab` | UEFI | Encerra Boot Services; inicia drivers de laboratório QEMU. |
| `exit` | UEFI | Volta ao firmware. |
| `halt` | boot / lab | Para a CPU; não desliga a alimentação. |
| `net` | lab | Mostra link da E1000. |
| `usb` | lab | Mostra estado do teclado HID. |
| `ping` | lab | Testa apenas gateway QEMU 10.0.2.2 (ARP + ICMP). |
| `snake` | UEFI / lab | Executa Snake do pacote (WASD, Q para sair). |
| `storage` | UEFI / lab | Grava e relê arquivo de demonstração; altera o volume. |
| `gamefile` | lab | Lê SNAKE.EFI, verifica MZ e imprime tamanho em bytes. |
| `keytest` | boot / lab | Espera 500 ms; imprime byte ou tempo esgotado. |
| `rtc` | lab | Lê relógio CMOS em HH:MM:SS, sem conversão de fuso. |
| `lspci` | lab | Lista funções PCI do barramento 00 com IDs e classe. |
| `ram` | boot / lab | Mostra RAM convencional, KiB livres e páginas do alocador. |
| `rom` | boot / lab | Mostra fabricante/revisão, versão UEFI e RAM de runtime. |
| `ramtest` | boot / lab | Aloca, verifica e libera uma página de 4 KiB. |
| `ctest` | boot / lab | Testa heap e operações de memória. |
| `sched` | boot / lab | Testa ordem das tarefas cooperativas. |
| `vmtest` | lab | Experimento temporário de alias de paginação. |
| `inttest` | lab | Teste temporário de interrupção de software na IDT. |
| `display` | boot / lab | Abre demo GOP; I alterna painel, Q/Esc sai. |
| `dgtest` | lab | Executa diagnóstico da plataforma DoomGeneric (não o Doom). |

Os comandos são ASCII em minúsculas; a linha recebe até 128 caracteres imprimíveis. Só `echo` e `ls` aceitam argumentos; `ls` aceita apenas as três formas acima, com caminhos sensíveis a maiúsculas. Os comandos de drivers podem ser reconhecidos após `boot`, mas ficam indisponíveis sem os dispositivos lab. Use `lab` apenas em uma VM descartável.

| Tecla | Efeito |
| --- | --- |
| Enter / LF | Envia a linha (CRLF é tratado uma vez) |
| Backspace / DEL | Apaga o último byte |
| Ctrl+U | Apaga a linha se o dispositivo repassar a combinação |
| WASD / Q | Direção no Snake / sair |
| I / Q / Esc | Alterna painel gráfico / volta ao terminal |
| Setas, Ctrl, Shift, Espaço | Diagnóstico USB HID bruto; Q/Esc sai |

A entrada UEFI depende do firmware. A entrada nativa consulta COM1 e PS/2 com códigos do conjunto 1 e layout US, mais o teclado UHCI HID boot no lab. A serial usa 115200 8N1. `Ask()` aguarda; `Ask(ms)` aguarda os milissegundos indicados via temporizador do firmware ou polling PIT; timeout retorna -2. `Native()` informa o modo nativo; `Say` e `Put` escrevem no console ativo. Veja a [referência da linguagem](https://github.com/edwardzerov2/letter/blob/main/wiki/pt/Home.md) para sintaxe; imports Math não existem nesse alvo.
