# Latter USB · UEFI x86-64

O pacote inicia uma aplicação EFI com terminal interativo e um kernel experimental. No console UEFI, `snake` carrega o jogo do volume e `storage` grava e relê `EFI/LATTER.DAT`. No kernel nativo, o modo `lab` inicializa UHCI, enumera USB Mass Storage na segunda porta e grava/relê `LATTER.DAT` em FAT32 usando SCSI Bulk-Only. O driver ainda cobre o layout de teste, não um filesystem geral. Os comandos alteram a imagem de disco; teste no QEMU antes de usar mídia física. O binário é experimental e não assinado. Firmware com Secure Boot pode recusá-lo. Não há suporte a BIOS legado, UEFI de 32 bits ou ARM.

## Teste com teclado USB

1. Use um pendrive vazio, já formatado em FAT32. Guarde uma cópia de qualquer conteúdo importante antes de preparar a mídia. Não use a partição EFI do computador.
2. Extraia o ZIP em uma pasta. Copie somente a pasta **EFI** para a raiz do pendrive. O caminho deve ficar **EFI/BOOT/BOOTX64.EFI**. Se já houver uma pasta EFI, preserve-a e use outra mídia.
3. Ejete o pendrive, reinicie e escolha a entrada UEFI correspondente ao dispositivo no menu temporário de inicialização.
4. Ao ver `latter>`, digite `help`, `status`, `echo ola`, `storage` e `snake`. Use WASD para jogar e Q para sair. Use Backspace para apagar um caractere e Ctrl+U para limpar a linha caso o firmware repasse essa combinação. Use `exit` para devolver o controle ao firmware.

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
| `snake` | Carrega e executa `EFI/GAMES/SNAKE.EFI` do volume de boot |
| `storage` | Grava e relê `EFI/LATTER.DAT` no volume de boot |
| `exit` | Retorna ao firmware, apenas no modo UEFI |
| `boot` | Entra no kernel nativo, apenas no modo UEFI |
| `halt` | Para a CPU no modo nativo. Não desliga a alimentação |

O modo nativo usa a memória de vídeo já configurada pelo GOP para desenhar uma grade de 80 por 25 caracteres em RGB ou BGR de 32 bits, com resolução mínima de 640 por 400. Também envia a saída para COM1 em 115200 8N1. A entrada consulta COM1 e um controlador PS/2 com códigos traduzidos do conjunto 1, em teclado US. No modo `lab`, o UHCI também atende o teclado HID da primeira porta e USB Mass Storage da segunda. Sem framebuffer compatível, a saída nativa depende da serial. O kernel ainda não tem xHCI, hubs USB, multitarefa ou tratamento geral de interrupções.

## Alternativa com imagem de disco

`latter-uefi.img` é uma imagem bruta de 64 MiB com tabela MBR, partição EFI de tipo EF e FAT32. A imagem pressupõe setores lógicos de 512 bytes. Também pode ser aberta em uma máquina virtual UEFI. Para exercitar a geometria de uma mídia anunciada como 32 GB, `make test-image-32g` cria `build/usb/latter-uefi-32g.img`, uma imagem esparsa de 30 GB decimais com clusters de 4 KiB; `make qemu-usb-32g OVMF=/caminho/OVMF.4m.fd` inicia essa imagem no QEMU. Ela deixa uma margem para diferenças de capacidade entre fabricantes. O arquivo esparso ocupa no disco apenas os dados que foram escritos, mas o espaço lógico livre do volume continua próximo de 30 GB. Para gravar uma imagem em um pendrive real, verifique o modelo e a capacidade do destino. **Restaurar a imagem substitui as partições e os dados desse dispositivo.** Copiar o arquivo .img como arquivo comum não prepara a mídia.

O arquivo SHA256SUMS permite verificar o conteúdo extraído com `sha256sum -c SHA256SUMS` na pasta do ZIP.

## Compilar e verificar no repositório

São necessários GCC para x86-64, o compilador da Latter com suporte a Dear Kernel, GNU Make, Python 3, GNU as e GNU ld com emulação i386pep. Confira a lista de emulações com `ld -V`. O teste do host usa ainda um compilador C para o simulador de firmware. O executável EFI contém código de Latter, C freestanding e Assembly, sem libc ou chamadas de sistema Linux.

```sh
make usb
make test-usb
```

O alvo `Dear Kernel,` aceita `Native()` para consultar o modo, `Ask()` bloqueante, `Ask(ms)` com tempo limite no firmware e no kernel deste repositório, `Put`, `Say` e retorno para o controlador do terminal. No kernel, `Ask(ms)` consulta a entrada e usa o PIT entre consultas. Retorna -2 ao esgotar o prazo. O comando `keytest` aguarda uma tecla por 500 ms. O alvo não aceita importação Math. O código 42 solicita a transição de UEFI para o kernel. O Makefile chama o compilador externo e monta o resultado com os drivers locais deste repositório. Consulte o README para configurar LATTER_DIR ou LATTERC.

O teste local percorre as cadeias FAT, compara o binário e carrega o PE em endereço diferente da base preferida. O simulador de Linux x86-64 fornece serviços UEFI e simula portas e framebuffer. Só execute o teste com o binário produzido a partir de fontes confiáveis. Ele não valida a inicialização em firmware real.

Para testar com QEMU e OVMF, aponte o alvo para a imagem combinada do firmware x86-64. O disco dentro de `build/usb` é gravável e descartável:

```sh
make qemu-usb OVMF=/usr/share/edk2/x64/OVMF.4m.fd
```

Digite `storage` antes de `lab` para testar o arquivo via UEFI. Depois digite `lab` para entrar no kernel nativo e `storage` para gravar e reler `LATTER.DAT` pela USB Mass Storage e FAT32 nativas. O arquivo sobrevive a reinícios do QEMU. `snake` continua carregando o jogo pelo UEFI; o acesso nativo a arquivos de jogos ainda não está ligado ao loader. A saída do QEMU inclui o console serial. O comando `boot` inicia o kernel sem os drivers do modo lab.

## Modo lab para QEMU

Não use `lab` em máquinas físicas. O modo pressupõe um PC i440FX virtual com PCI no barramento 0, memória abaixo de 4 GiB, DMA com mapeamento identidade e sem IOMMU. O modo normal `boot` não inicializa esses drivers.

1. No repositório, rode `make qemu-lab OVMF=/caminho/OVMF_CODE.fd OVMF_VARS=/caminho/OVMF_VARS.fd` com dois arquivos de firmware correspondentes.
2. Na janela da VM, digite `lab` no console UEFI. A transição encerra os serviços do firmware. O teclado USB fica na primeira porta da UHCI e o disco USB na segunda.
3. Digite `usb` para consultar a configuração do teclado, `net` para verificar a E1000 e `storage` para gravar e reler o arquivo FAT32. Se o teclado não responder, tente o terminal serial do QEMU.
4. Digite `ping` para testar exclusivamente o gateway 10.0.2.2. O teste envia ARP e aguarda uma resposta ICMP com sequência e conteúdo correspondentes. Cada consulta reinicia o prompt. Aguarde o link subir e repita se necessário.
5. Use `halt` para parar a CPU e feche a VM.

A configuração de rede usa Ethernet Intel 82540EM (8086:100e), endereço fixo 10.0.2.15/24 e gateway da rede de usuário do QEMU. Não há DHCP, DNS, TCP, Wi-Fi ou acesso geral à internet. O UHCI cobre teclado HID boot na primeira porta e Mass Storage Bulk-Only na segunda, sem hubs, reconexão ou xHCI. A camada FAT32 nativa grava um arquivo na primeira entrada livre do primeiro setor do diretório raiz, com clusters de 512 bytes ou mais; ainda não oferece navegação de diretórios nem leitura genérica de arquivos. Há suporte básico a letras, números, Shift, Enter, Backspace e Ctrl+U.

O simulador testa um modelo reduzido do hardware, inclusive a digitação de comandos por relatórios HID e a resposta ICMP. Ele não valida a temporização elétrica, a compatibilidade real com o firmware ou os dispositivos virtuais do QEMU.

No terminal do modo `lab`, `gamefile` lê `EFI/GAMES/SNAKE.EFI` na memória do
kernel e imprime o tamanho em bytes após conferir a assinatura MZ. O comando
permite verificar a leitura do jogo antes de executar qualquer aplicação.

Na VM iniciada com `make qemu-lab`, digite `lab` e depois `snake`. O kernel
lê a seção nativa do jogo da FAT32 e aceita a versão que acompanha a build.
WASD controla a direção e Q volta ao terminal. A saída serial usa ANSI.

O framebuffer interpreta `ESC [ H` para voltar à primeira célula a cada
quadro, mantendo o tabuleiro na mesma posição na tela.

## Relógio e PCI no laboratório

Inicie com `make qemu-lab` e digite `lab` no console UEFI. Use `rtc` para
consultar a hora do CMOS em HH:MM:SS, sem conversão de fuso. A leitura
espera duas amostras iguais e desiste após oito tentativas. O relógio
não é ajustado pelo kernel.

Use `lspci` para consultar o barramento 00. Por exemplo, em
`00:01.0 8086:100e 0200`, o primeiro campo indica barramento, slot e função,
o segundo identifica fabricante e dispositivo, e o último contém classe
e subclasse em hexadecimal. O endereço varia conforme a configuração.
A consulta não percorre pontes nem altera a configuração dos dispositivos.

## Memória e firmware

Use `QEMU_RAM=1G` no comando make para alterar o padrão de 256 MiB.
Após `boot` ou `lab`, execute:

- `ram` mostra memória convencional do mapa final UEFI, saldo do alocador
  e quantidade de páginas disponíveis. A RAM instalada inclui regiões
  reservadas e por isso pode ser maior.
- `ramtest` reserva uma página de 4 KiB, verifica dois padrões e libera
  a página. O teste não percorre toda a memória.
- `rom` mostra fabricante, revisão do firmware, versão UEFI e memória
  de código/dados de runtime. O último valor mede RAM. O tamanho do
  arquivo OVMF_CODE é verificado no host pelo iniciador lab.sh do ZIP.

O alocador físico assume mapeamento identidade e execução sem concorrência.
Só usa páginas convencionais entre 1 MiB e 4 GiB, excluindo páginas
protegidas, especiais ou de runtime. O kernel mantém as áreas de boot
reservadas. Mapa inválido desativa alocações. Sem paginação permanente própria,
swap ou isolamento de processos nesta versão.

## Runtime x86-64 experimental

No terminal nativo (`boot` ou `lab`):

- `ctest` aloca, move, redimensiona e libera memória. O heap estático de
  512 KiB tem alinhamento de 16 bytes e reúne blocos livres adjacentes.
  A interface em runtime/latter.h oferece dez funções de memória e strings.
- `sched` intercala duas tarefas cooperativas e verifica a ordem. Há quatro
  slots com pilhas de 16 KiB. Cada tarefa deve devolver o controle com
  task_yield ou retornar. O chamador avança a fila com task_step. Apenas
  tarefas de kernel, uma CPU, ABI System V sem SIMD nem ponto flutuante.

Somente no QEMU, modo `lab`, com imagem descartável:

- `vmtest` requer cinco páginas livres, paginação de quatro níveis, slot
  256 da PML4 livre, mapeamento identidade e PCID desligado. Copia a raiz
  ativa, adiciona um endereço virtual de supervisor, troca CR3, verifica
  a escrita pelo segundo endereço, restaura CR3 e libera as páginas.
- `inttest` copia a IDT atual, instala uma porta de interrupção de nível
  zero, executa INT 0xF1 e volta por IRETQ. Restaura a IDT. As interrupções
  externas continuam desabilitadas. Não há preempção nem recuperação de
  falhas de página. Se uma dessas experiências travar, reinicie a VM.

`make test-runtime` testa a troca de pilhas e o heap no host e valida as
estruturas de paginação e da IDT em memória. `make test-native-runtime`
requer QEMU, OVMF e OVMF_VARS. Executa os comandos pela serial da VM.

## Tela gráfica

Abra o QEMU com uma janela de vídeo e escolha `lab` ou `boot` no prompt
UEFI. No prompt nativo, digite `display`. Use I para ocultar ou mostrar o
painel e Q para voltar ao terminal. A serial também aceita essas teclas.
A saída gráfica usa o framebuffer GOP em RGBX ou BGRX de 32 bits a partir
de 640×400. A resolução vem do firmware. O desenho é feito pela CPU.
O painel informa o heap livre em KiB inteiros. O programa não inicia um
servidor de janelas e não requer Mesa.

## Diagnóstico de plataforma para DoomGeneric

No QEMU com vídeo e teclado USB, digite `lab` e depois `dgtest`.
O cartão de teste é estático. Pressione e solte teclas para atualizar o
código e o tempo. Q ou Esc volta ao terminal. Há um limite de cerca de 30 s.
A janela precisa ter foco. Esta tela lê o teclado HID da VM, sem COM1.

O adaptador em runtime/dg.c apresenta pixels de 32 bits a 320×200 em 4:3.
O contador de milissegundos usa FRNUM do UHCI e exige uma amostra em menos
de 2048 ms para não perder voltas. Sem áudio, mouse ou aceleração 3D.
Para conferir a interface com os cabeçalhos de ozkl/doomgeneric:

```sh
make check-dg-api DG_INCLUDE=/caminho/doomgeneric/doomgeneric
```

Esse alvo só compila o objeto da plataforma. O diagnóstico padrão fornece
seu próprio buffer. A integração futura precisa ligar o motor em lugar do
diagnóstico, chamar game_video antes da inicialização, ampliar o heap,
fornecer as funções C ausentes e ler os dados de um IWAD compatível.
O pacote não contém motor nem dados de jogo.
