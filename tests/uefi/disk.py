"""Walk the partition and FAT chains without using the image writer."""
from pathlib import Path
from struct import unpack_from
from hashlib import sha256
from mmap import mmap, ACCESS_READ
import sys

base = Path('build/usb')
disk_path = Path(sys.argv[1]) if len(sys.argv) > 1 else base/'latter-uefi.img'
with disk_path.open('rb') as disk:
    image = mmap(disk.fileno(), 0, access=ACCESS_READ)
assert image[510:512] == b'\x55\xaa' and image[450] == 0xef
first, total = unpack_from('<II', image, 454)
assert first >= 1 and (first + total)*512 == len(image)
start = first*512
boot = image[start:start+512]
assert boot[510:] == b'\x55\xaa' and boot[82:90] == b'FAT32   '
bps, unit, reserved, count = unpack_from('<HBHB', boot, 11)
assert bps == 512 and count == 2 and unit > 0 and not unit & (unit-1)
hidden, sectors, fat = unpack_from('<III', boot, 28)
root, fsinfo, backup = unpack_from('<IHH', boot, 44)
assert (hidden, sectors) == (first, total)
assert boot == image[start+backup*bps:start+(backup+1)*bps]
fat_base = start + reserved*bps
table = image[fat_base:fat_base+fat*bps]
assert table == image[fat_base+fat*bps:fat_base+2*fat*bps]
area = fat_base + fat*bps*count
stride = bps*unit
clusters = (len(image)-area)//stride
assert clusters >= 65525 and len(table) >= 4*(clusters+2)
visited = set()


def chain(c):
    data = bytearray()
    while c < 0xffffff8:
        assert 2 <= c <= clusters+1 and c not in visited
        visited.add(c)
        offset = area+(c-2)*stride
        data.extend(image[offset:offset+stride])
        c = unpack_from('<I', table, 4*c)[0] & 0xfffffff
    return data


def entry(data, name):
    hits = [data[i:i+32] for i in range(0,len(data),32)
            if data[i:i+11] == name]
    assert len(hits) == 1
    return hits[0]


def cluster(item):
    return (unpack_from('<H',item,20)[0]<<16) | unpack_from('<H',item,26)[0]


def file_data(directory, name):
    item = entry(directory, name)
    assert not item[11] & 16
    size = unpack_from('<I',item,28)[0]
    data = chain(cluster(item))
    assert size <= len(data) < size+stride
    return data[:size]


root_dir = chain(root)
efi_dir = chain(cluster(entry(root_dir, b'EFI        ')))
boot_dir = chain(cluster(entry(efi_dir, b'BOOT       ')))
games_dir = chain(cluster(entry(efi_dir, b'GAMES      ')))
boot = file_data(boot_dir, b'BOOTX64 EFI')
snake = file_data(games_dir, b'SNAKE   EFI')
assert boot == (base/'BOOTX64.EFI').read_bytes()
assert snake == (base/'GAMES/SNAKE.EFI').read_bytes()
if any(root_dir[i:i+11] == b'LATTER  DAT' for i in range(0,len(root_dir),32)):
    saved = file_data(root_dir, b'LATTER  DAT')
    assert saved == b'Latter OS native storage OK.\n'
assert image[start+fsinfo*bps:start+fsinfo*bps+4] == b'RRaA'
assert image[start+fsinfo*bps+484:start+fsinfo*bps+488] == b'rrAa'
free_hint = unpack_from('<I',image,start+fsinfo*bps+488)[0]
assert free_hint == 0xffffffff or free_hint <= clusters
print('ESP FAT32: BOOTX64.EFI', len(boot), 'bytes;',
      'SNAKE.EFI', len(snake), 'bytes;', sha256(snake).hexdigest())
