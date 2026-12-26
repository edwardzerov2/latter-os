# Roadmap e validação

[← Referência](Home.md) · [English](../Roadmap.md) | Português | [Español](../es/Roadmap.md)

## Estado e próximos passos

| Área | Estado atual | Próximo marco |
| --- | --- | --- |
| Boot e console | UEFI x86-64 e terminal nativo por polling implementados | Validar em outros firmwares/VMs; boot físico não confirmado |
| Drivers | PCI lab, UHCI HID/armazenamento USB, E1000, RTC | Suporte seguro a outros controladores (não implementado), sem lab físico |
| Filesystem | Abstração de blocos, leitura/listagem FAT32 8.3 e escrita demo | Criar/fechar/reabrir/ler/atualizar/remover genericamente, alocação e erros seguros |
| Apps | Snake do pacote, cópia nativa incorporada correspondente | Loader geral validado e contrato estável de aplicação |
| Runtime | Alocador de páginas, heap pequeno, tarefas cooperativas; experimentos VM/IDT isolados | Paginação permanente, tratamento de erros, runtime mais robusto |
| Gráficos | Console/demo GOP, diagnóstico do adaptador DoomGeneric | Integração do motor, assets, entrada/áudio e heap maior |
| Organização do volume | Volume EFI FAT32 único em MBR | Separar sistema/dados e preservar saves em atualizações |
| ARM64 | Não implementado no OS | Definir boot, memória e dispositivos da arquitetura; alvo cruzado da linguagem é separado |
| Localização | Documentação canônica em inglês; traduções pt/es | Catálogo de mensagens, comandos estáveis, ajuda e diagnósticos traduzidos; sem seletor de idioma ainda |

O roadmap original evoluiu de boot/console (etapa 0), teclado/armazenamento lab (1), abstração de bloco (2), arquivos/diretórios genéricos (3), Snake nativo (4), até organização do volume (5). Leitura e listagem já existem; escrita arbitrária e carregamento geral não.

## Limite das verificações

Testes no host cobrem geometria do disco, bytes EFI, PE realocado com firmware/portas simulados, modelos HID e ICMP, cadeias FAT, memória, runtime, tela e gamefile. O roadmap histórico registrou testes lab no QEMU com imagens pequena e grande. Isso não comprova compatibilidade física. Scripts opcionais atuais exercitam Snake nativo e runtime por serial no QEMU; execute novamente antes de afirmar novos resultados de integração.

Cada etapa deve ser executável e testada. Nunca automatize alterações em mídia física. Backend ARM64 e bootstrap nativo da linguagem não comprovam boot ARM64 do OS.
