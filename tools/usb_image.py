"""Build an MBR removable disk with one FAT32 EFI System Partition."""
from hashlib import sha256
from pathlib import Path
from struct import pack_into
import sys

SECTOR = 512
START = 2048
RESERVED = 32
LABEL = b'LATTER     '


def chs(lba):
    cylinder, offset = divmod(lba, 255*63)
    head, sector = divmod(offset, 63)
    return bytes((head, sector+1 | (cylinder >> 2 & 192), cylinder & 255))


def directory_entry(name, attr, cluster, size=0):
    assert len(name) == 11 and cluster < 65536
    entry = bytearray(32)
    entry[:11] = name
    entry[11] = attr
    for pos in [16, 18, 24]:
        pack_into('<H', entry, pos, 0x5021)  # 2020-01-01
    pack_into('<HI', entry, 26, cluster, size)
    return entry


def create(efi, snake, path, total_mib=64):
    total = total_mib * 2048
    size = total - START
    sectors_per_cluster = 8 if total_mib >= 2048 else 1
    fat = 1
    for _ in range(16):
        clusters = (size - RESERVED - 2 * fat) // sectors_per_cluster
        needed = ((clusters + 2) * 4 + SECTOR - 1) // SECTOR
        if needed == fat:
            break
        fat = needed
    else:
        raise ValueError('FAT geometry did not converge')
    data = START + RESERVED + 2 * fat
    clusters = (total - data) // sectors_per_cluster
    assert 65525 <= clusters <= fat * (SECTOR // 4) - 2
    cluster_bytes = sectors_per_cluster * SECTOR
    boot_length = (len(efi) + cluster_bytes - 1) // cluster_bytes
    snake_length = (len(snake) + cluster_bytes - 1) // cluster_bytes
    assert efi[:2] == snake[:2] == b'MZ'
    assert 0 < boot_length + snake_length < clusters - 4
    if path.is_symlink() or (path.exists() and not path.is_file()):
        raise ValueError('regular output file required')

    mbr = bytearray(SECTOR)
    mbr[440:444] = sha256(efi).digest()[:4]
    pack_into('<B3sB3sII', mbr, 446, 0, chs(START), 0xef,
              chs(total-1), START, size)
    mbr[510:] = b'\x55\xaa'
    bpb = bytearray(SECTOR)
    bpb[:11] = b'\xeb\x58\x90LATTER  '
    pack_into('<HBHBHHBHHHII', bpb, 11, SECTOR, sectors_per_cluster,
              RESERVED, 2, 0, 0, 0xf8, 0, 63, 255, START, size)
    pack_into('<IHHIHH', bpb, 36, fat, 0, 0, 2, 1, 6)
    bpb[64] = 0x80
    bpb[66] = 0x29
    bpb[67:71] = sha256(efi).digest()[4:8]
    bpb[71:82] = LABEL
    bpb[82:90] = b'FAT32   '
    bpb[90:94] = b'\xfa\xf4\xeb\xfd'
    bpb[510:] = b'\x55\xaa'
    info = bytearray(SECTOR)
    info[:4] = b'RRaA'
    pack_into('<4sII', info, 484, b'rrAa',
              clusters-4-boot_length-snake_length, 6+boot_length+snake_length)
    info[510:] = b'\x55\xaa'

    entries = bytearray(fat*SECTOR)
    end = 0x0fffffff
    pack_into('<6I', entries, 0, 0xffffff8, end, end, end, end, end)
    for i in range(boot_length):
        pack_into('<I', entries, 4*(6+i), end if i+1 == boot_length else 7+i)
    snake_start = 6 + boot_length
    for i in range(snake_length):
        pack_into('<I', entries, 4*(snake_start+i),
                  end if i+1 == snake_length else snake_start+i+1)

    root = directory_entry(LABEL, 8, 0) + directory_entry(b'EFI        ', 16, 3)
    efi_dir = (directory_entry(b'.          ', 16, 3) +
               directory_entry(b'..         ', 16, 2) +
               directory_entry(b'BOOT       ', 16, 4) +
               directory_entry(b'GAMES      ', 16, 5))
    boot_dir = (directory_entry(b'.          ', 16, 4) +
                directory_entry(b'..         ', 16, 3) +
                directory_entry(b'BOOTX64 EFI', 32, 6, len(efi)))
    games_dir = (directory_entry(b'.          ', 16, 5) +
                 directory_entry(b'..         ', 16, 3) +
                 directory_entry(b'SNAKE   EFI', 32, snake_start, len(snake)))
    with path.open('wb') as out:
        out.truncate(total*SECTOR)
        for lba, content in [(0, mbr), (START, bpb), (START+1, info),
                             (START+6, bpb), (START+7, info),
                             (START+RESERVED, entries),
                             (START+RESERVED+fat, entries), (data, root),
                             (data+sectors_per_cluster, efi_dir),
                             (data+2*sectors_per_cluster, boot_dir),
                             (data+3*sectors_per_cluster, games_dir)]:
            out.seek(lba*SECTOR)
            out.write(content)
        for start, content in [(6, efi), (snake_start, snake)]:
            out.seek((data+(start-2)*sectors_per_cluster)*SECTOR)
            out.write(content)


if __name__ == '__main__':
    create(Path(sys.argv[1]).read_bytes(), Path(sys.argv[2]).read_bytes(),
           Path(sys.argv[3]) if len(sys.argv) > 3 else Path('build/usb/latter-uefi.img'),
           int(sys.argv[4]) if len(sys.argv) > 4 else 64)
