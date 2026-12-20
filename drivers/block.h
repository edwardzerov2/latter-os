#pragma once
#include "types.h"

// Filesystems depend on this sector interface, not a specific controller.
struct block_device {
    u32 sector_size;
    int (*read_sector)(u32 lba,u8 *buffer);
    int (*write_sector)(u32 lba,u8 *buffer);
    int (*flush)(void);
};
