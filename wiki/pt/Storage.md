# Dispositivos de bloco e FAT32

[← Referência](Home.md) · [English](../Storage.md) | Português | [Español](../es/Storage.md)

## Layout e limites

MBR com uma partição EFI FAT32 (tipo EF, LBA 2048), setores lógicos de 512 bytes. A imagem pequena tem 64 MiB (clusters de 512 bytes); a grande esparsa tem 28.610 MiB (~30 GB decimais, clusters de 4 KiB). A maior exige capacidade lógica suficiente no destino. Extrair e copiar a pasta EFI não é o mesmo que restaurar a imagem bruta; a restauração substitui a tabela de partições e os dados do destino.

UEFI usa serviços de arquivos do firmware. `storage` grava/relê `EFI/LATTER.DAT`. Lab usa UHCI porta 2, USB Mass Storage Bulk-Only, SCSI INQUIRY, READ(10), WRITE(10), SYNCHRONIZE CACHE; grava/relê `LATTER.DAT` na raiz. A escrita nativa é demonstrativa: um arquivo, primeiro setor do diretório raiz, um setor de dados, sem criação/remoção/renomeação arbitrária. Listagem e leitura seguem cadeias FAT e componentes 8.3; sem nomes longos. O leitor nativo exige EOC exatamente no último cluster de arquivos não vazios; rejeita capacidade insuficiente e cadeias inválidas. Descarte saída parcial em falha.

## Interfaces de bloco e filesystem

`u8/u16/u32/u64` são inteiros sem sinal nas larguras indicadas. LBA é o número do setor. Todos os callbacks de setor retornam 1 em sucesso, 0 em falha. `block_device.sector_size` deve ser 512 para FAT32.


| Função | Contrato |
| --- | --- |
| `int (*read_sector)(u32 lba, u8 *buffer)` | Lê 512 bytes para buffer. |
| `int (*write_sector)(u32 lba, u8 *buffer)` | Grava 512 bytes de buffer. |
| `int (*flush)(void)` | Sincroniza as gravações. |
| `int fat32_list_dir(struct block_device *disk, const u8 path[][11], u32 depth, u8 *output, u32 capacity)` | Caminho: depth componentes 8.3, 11 bytes preenchidos com espaços. Retorna quantidade de bytes ou -1 em erro; saída sem NUL. |
| `int fat32_list_root(struct block_device *disk, u8 *output, u32 capacity)` | Lista raiz; mesmo retorno. |
| `int fat32_read_file(struct block_device *disk, const u8 path[][11], u32 depth, u8 *output, u32 capacity, u32 *file_size)` | Lê arquivo no buffer do chamador. Retorna 1 em sucesso, tamanho por file_size; 0 com tamanho zero em falha. |
