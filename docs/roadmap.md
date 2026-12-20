# Roadmap do Latter OS

O critério é manter cada etapa pequena, executável e verificável em QEMU. A árvore de código continua modular (`kernel/`, `drivers/`, `tests/`); a organização Unix pertence ao filesystem apresentado pelo sistema e fica para depois que leitura de arquivos e diretórios estiver estável.

## Etapa 0 — Boot e console UEFI

**Feita.** Inicializa o terminal, recebe teclado pelo firmware, carrega `EFI/GAMES/SNAKE.EFI` e executa o jogo antes de `ExitBootServices`.

## Etapa 1 — Entrada e armazenamento nativos de laboratório

**Feita no QEMU.** UHCI atende o teclado HID na porta 1 e USB Mass Storage Bulk-Only na porta 2. O kernel envia comandos SCSI, lê e grava setores de 512 bytes e cria ou atualiza `LATTER.DAT` no primeiro setor do diretório raiz FAT32. O teste foi executado em imagens de 64 MiB e 30 GB.

Limites conhecidos: modo `lab`, chipset i440FX/PIIX3, sem hubs ou xHCI; uma partição MBR; arquivo de demonstração no setor inicial do diretório raiz. O modo `boot` simples não inicializa esses drivers. Não assumir compatibilidade com hardware físico ainda.

## Etapa 2 — Separar transporte de bloco e FAT32

**Próxima.** Definir uma interface de bloco com leitura e escrita de setores e manter USB Mass Storage como backend. Mover validação de partição/FAT para uma camada separada e cobrir geometria inválida, dispositivo ausente e erros SCSI com testes reproduzíveis.

Critério de conclusão: os testes de filesystem usam um disco em memória sem depender do controlador USB, e o mesmo roundtrip continua passando no QEMU.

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
