# Dispositivos de bloques y FAT32

[← Referencia](Home.md) · [English](../Storage.md) | [Português](../pt/Storage.md) | Español

## Disposición y límites

MBR con una partición EFI FAT32 (tipo EF, LBA 2048), sectores lógicos de 512 bytes. La imagen pequeña tiene 64 MiB (clústeres de 512 bytes); la grande dispersa tiene 28.610 MiB (~30 GB decimales, clústeres de 4 KiB). La grande exige capacidad lógica suficiente en el destino. Extraer y copiar la carpeta EFI no equivale a restaurar la imagen bruta; restaurarla sustituye tabla de particiones y datos del destino.

UEFI usa servicios de archivos del firmware. `storage` escribe/relee `EFI/LATTER.DAT`. Lab usa UHCI puerto 2, USB Mass Storage Bulk-Only, SCSI INQUIRY, READ(10), WRITE(10), SYNCHRONIZE CACHE; escribe/relee `LATTER.DAT` en la raíz. La escritura nativa es una demostración: un archivo, primer sector del directorio raíz, un sector de datos, sin creación/borrado/cambio de nombre arbitrarios. Listado y lectura siguen cadenas FAT y componentes 8.3; sin nombres largos. El lector nativo exige EOC exactamente en el último clúster de archivos no vacíos; rechaza capacidad insuficiente y cadenas inválidas. Descarte salida parcial si falla.

## Interfaces de bloques y sistema de archivos

`u8/u16/u32/u64` son enteros sin signo con los anchos indicados. LBA es el número de sector. Todos los callbacks de sector devuelven 1 en éxito, 0 en fallo. `block_device.sector_size` debe ser 512 para FAT32.


| Función | Contrato |
| --- | --- |
| `int (*read_sector)(u32 lba, u8 *buffer)` | Lee 512 bytes en buffer. |
| `int (*write_sector)(u32 lba, u8 *buffer)` | Escribe 512 bytes desde buffer. |
| `int (*flush)(void)` | Sincroniza escrituras. |
| `int fat32_list_dir(struct block_device *disk, const u8 path[][11], u32 depth, u8 *output, u32 capacity)` | Ruta: depth componentes 8.3 de 11 bytes rellenados con espacios. Devuelve cantidad de bytes o -1 en error; salida sin NUL. |
| `int fat32_list_root(struct block_device *disk, u8 *output, u32 capacity)` | Lista raíz; mismo retorno. |
| `int fat32_read_file(struct block_device *disk, const u8 path[][11], u32 depth, u8 *output, u32 capacity, u32 *file_size)` | Lee archivo en buffer del llamador. Devuelve 1 en éxito, tamaño por file_size; 0 con tamaño cero en fallo. |
