# Roadmap do Latter OS

O critério é manter cada etapa pequena, executável e verificável em QEMU. A árvore de código continua modular (`kernel/`, `drivers/`, `tests/`); a organização Unix pertence ao filesystem apresentado pelo sistema e fica para depois que leitura de arquivos e diretórios estiver estável.

## Etapa 0 — Boot e console UEFI

**Feita.** Inicializa o terminal, recebe teclado pelo firmware, carrega `EFI/GAMES/SNAKE.EFI` e executa o jogo antes de `ExitBootServices`.

## Etapa 1 — Entrada e armazenamento nativos de laboratório

**Feita no QEMU.** UHCI atende o teclado HID na porta 1 e USB Mass Storage Bulk-Only na porta 2. O kernel envia comandos SCSI, lê e grava setores de 512 bytes e cria ou atualiza `LATTER.DAT` no primeiro setor do diretório raiz FAT32. O teste foi executado em imagens de 64 MiB e 30 GB.

Limites conhecidos: modo `lab`, chipset i440FX/PIIX3, sem hubs ou xHCI; uma partição MBR; arquivo de demonstração no setor inicial do diretório raiz. O modo `boot` simples não inicializa esses drivers. Não assumir compatibilidade com hardware físico ainda.

## Etapa 2 — Separar transporte de bloco e FAT32

**Feita.** `drivers/block.h` define leitura, escrita e flush de setores. A FAT recebe essa interface; o backend atual executa as operações por SCSI Bulk-Only sobre UHCI. O roundtrip continua validado no QEMU com a imagem de 30 GB.

O teste de filesystem totalmente em memória fica como parte da etapa seguinte, quando as operações de arquivo forem extraídas da rotina de demonstração.

## Etapa 3 — Arquivos e diretórios genéricos

Implementar busca por nome, cadeia FAT, leitura por tamanho de arquivo, criação segura e diretórios encadeados. Expor operações pequenas que programas Latter possam usar sem conhecer USB, SCSI ou detalhes da FAT.

Critério de conclusão: criar, fechar, reabrir, ler, comparar e detectar arquivo ausente/corrompido em QEMU e nos testes do host.

## Etapa 4 — Carregar Snake pelo filesystem nativo

Usar a interface de arquivos da etapa 3 para localizar e carregar o jogo depois da entrada no kernel nativo. Definir o formato e o contrato de execução antes de escolher um loader maior. Preservar o carregamento UEFI como caminho de referência.

Critério de conclusão: `lab`, `snake`, teclado e saída do jogo funcionam sem chamar Boot Services.

## Etapa 5 — Organização do volume

Só depois de arquivos e diretórios confiáveis, definir partições e uma árvore de dados inspirada em Unix, começando pelo mínimo necessário para o projeto. Uma proposta inicial é separar a partição EFI dos dados e reservar diretórios para executáveis, configuração, saves e jogos. Não é necessário copiar o FHS inteiro.

Critério de conclusão: boot, atualização do sistema e dados do usuário podem coexistir sem sobrescrever saves; operações de formatação e atualização têm testes e documentação explícitos.

## Regra de entrega

Cada etapa deve terminar com testes, documentação atualizada e um commit local. Não publicar nem alterar mídia física como parte dos testes automatizados.

A leitura de arquivos 8.3 na raiz já usa a interface de blocos. O teste em
memória verifica nome ausente e capacidade insuficiente. No QEMU, o comando
`storage` reabre o arquivo pelo nome depois de sincronizar a escrita.

O leitor também aceita uma sequência de componentes FAT 8.3. Em `make test`,
o host usa esse mesmo leitor na imagem gerada para comparar cada byte de
`/EFI/GAMES/SNAKE.EFI` com o executável original.

**Snake no modo lab.** O comando `snake` lê o arquivo do jogo e localiza
a seção PE `.app` com o código Latter independente de posição. Para esta
primeira aplicação com privilégios do kernel, compara os bytes com a cópia
executável da mesma build e chama essa cópia. O buffer FAT permanece como
dados. Atualizar o jogo requer reconstruir também o kernel. O ABI usa R15
para as quatro operações de console e R14 para restaurar a pilha ao sair.

O alvo `make test-native-snake` usa OVMF_CODE e OVMF_VARS indicados nas
variáveis `OVMF` e `OVMF_VARS`. Ele inicia o QEMU com disco somente leitura,
espera dois quadros pela serial e verifica a volta ao terminal ao enviar Q.

**Validação de cadeias no host (etapa 3).** Para arquivos não vazios,
o leitor exige o marcador de fim no último cluster correspondente ao
tamanho declarado. Isso rejeita também cadeias com alocação excedente.
Em falhas, o tamanho retornado é zero e o chamador deve descartar os
dados parciais. O teste em memória cobre fragmentação, ciclos, fim
prematuro, cluster defeituoso e arquivo vazio. Para rodá-lo sem firmware:

```sh
gcc -std=c11 -O2 -Wall -Wextra -Werror tests/fat32.c -o /tmp/latter-fat32
/tmp/latter-fat32
```
