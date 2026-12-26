# Block devices and FAT32

[← Reference](Home.md) · English | [Português](pt/Storage.md) | [Español](es/Storage.md)

## Disk layout and limits

MBR with one EFI FAT32 partition (type EF, LBA 2048), logical sectors 512 bytes. The small raw image is 64 MiB (512-byte clusters); the sparse large image is 28,610 MiB (~30 GB decimal, 4 KiB clusters). The latter requires sufficient logical destination capacity. Extracting and copying the EFI directory is different from restoring the raw image; restoration replaces the destination partition table and data.

UEFI uses firmware file services. `storage` writes/rereads `EFI/LATTER.DAT`. Lab uses UHCI port 2, USB Mass Storage Bulk-Only, SCSI INQUIRY, READ(10), WRITE(10), SYNCHRONIZE CACHE; writes/rereads root `LATTER.DAT`. The native writer is a demo: one file, first root-directory sector, one data sector, no arbitrary create/delete/rename. Listing and reading follow FAT chains and 8.3 path components; no long-name support. The native reader requires EOC exactly at the last cluster for nonempty files, rejects insufficient capacity and malformed chains; discard partial output on failure.

## Block and filesystem interfaces

`u8/u16/u32/u64` are unsigned integers of the stated bit width. LBA is a sector number. All sector callbacks return 1 on success, 0 on failure. `block_device.sector_size` must be 512 for FAT32.


| Function | Contract |
| --- | --- |
| `int (*read_sector)(u32 lba, u8 *buffer)` | Read 512 bytes into buffer. |
| `int (*write_sector)(u32 lba, u8 *buffer)` | Write 512 bytes from buffer. |
| `int (*flush)(void)` | Synchronize writes. |
| `int fat32_list_dir(struct block_device *disk, const u8 path[][11], u32 depth, u8 *output, u32 capacity)` | Path: depth fixed-width, space-padded 8.3 components. Returns byte count, or -1 on error; output is not NUL-terminated. |
| `int fat32_list_root(struct block_device *disk, u8 *output, u32 capacity)` | List root; same return contract. |
| `int fat32_read_file(struct block_device *disk, const u8 path[][11], u32 depth, u8 *output, u32 capacity, u32 *file_size)` | Read file into caller buffer. Returns 1 on success, size via file_size; 0 with size zero on failure. |
