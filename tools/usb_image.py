"""Build an MBR removable disk with a single FAT32 EFI System Partition."""
from pathlib import Path
from struct import pack_into
from hashlib import sha256
import sys

SECTOR = 512
TOTAL = 131072  # 64 MiB; 512-byte logical sectors
START = 2048
SIZE = TOTAL - START
RESERVED = 32
FAT = 1008  # two FATs, one sector per cluster
DATA = START + RESERVED + 2 * FAT
CLUSTERS = TOTAL - DATA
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


def create(efi, path):
    assert 65525 <= CLUSTERS <= FAT * 128 - 2
    length = (len(efi) + 511) // 512
    assert efi[:2] == b'MZ' and 0 < length < CLUSTERS-4
    # This target is a build artifact, never a block device.
    if path.is_symlink() or (path.exists() and not path.is_file()):
        raise ValueError('regular output file required')
    mbr = bytearray(512)
    mbr[440:444] = sha256(efi).digest()[:4]
    pack_into('<B3sB3sII', mbr, 446, 0, chs(START), 0xef, chs(TOTAL-1), START, SIZE)
    mbr[510:] = b'\x55\xaa'
    bpb = bytearray(512)
    bpb[:11] = b'\xeb\x58\x90LATTER  '
    pack_into('<HBHBHHBHHHII', bpb, 11, 512, 1, RESERVED, 2, 0, 0, 0xf8, 0, 63, 255, START, SIZE)
    pack_into('<IHHIHH', bpb, 36, FAT, 0, 0, 2, 1, 6)
    bpb[64] = 0x80
    bpb[66] = 0x29
    bpb[67:71] = sha256(efi).digest()[4:8]
    bpb[71:82] = LABEL
    bpb[82:90] = b'FAT32   '
    bpb[90:94] = b'\xfa\xf4\xeb\xfd'
    bpb[510:] = b'\x55\xaa'
    info = bytearray(512)
    info[:4] = b'RRaA'
    pack_into('<4sII', info, 484, b'rrAa', CLUSTERS-3-length, 5+length)
    info[510:] = b'\x55\xaa'
    entries = bytearray(FAT*512)
    end = 0x0fffffff
    pack_into('<5I', entries, 0, 0xffffff8, end, end, end, end)
    for i in range(length):
        pack_into('<I', entries, 4*(5+i), end if i+1 == length else 6+i)
    root = directory_entry(LABEL, 8, 0) + directory_entry(b'EFI        ', 16, 3)
    dirs = []
    for cluster, parent in [(3, 0), (4, 3)]:
        dirs.append(directory_entry(b'.          ', 16, cluster) +
                    directory_entry(b'..         ', 16, parent))
    dirs[0] += directory_entry(b'BOOT       ', 16, 4)
    dirs[1] += directory_entry(b'BOOTX64 EFI', 32, 5, len(efi))
    with path.open('wb') as out:
        out.truncate(TOTAL*SECTOR)
        for lba, content in [(0, mbr), (START, bpb), (START+1, info), (START+6, bpb),
                             (START+7, info), (START+RESERVED, entries), (START+RESERVED+FAT, entries),
                             (DATA, root), (DATA+1, dirs[0]), (DATA+2, dirs[1]), (DATA+3, efi)]:
            out.seek(lba*SECTOR)
            out.write(content)


if __name__ == '__main__':
    create(Path(sys.argv[1]).read_bytes(), Path('build/usb/latter-uefi.img'))
