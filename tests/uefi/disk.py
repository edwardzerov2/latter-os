"""Walk the partition and FAT chains without using the image writer."""
from pathlib import Path
from struct import unpack_from
from hashlib import sha256
from mmap import mmap, ACCESS_READ

base = Path('build/usb')
with (base/'latter-uefi.img').open('rb') as disk:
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


data = chain(root)
for name in [b'EFI        ', b'BOOT       ', b'BOOTX64 EFI']:
    hits = [data[i:i+32] for i in range(0,len(data),32) if data[i:i+11] == name]
    assert len(hits) == 1
    entry = hits[0]
    cluster = (unpack_from('<H',entry,20)[0]<<16) | unpack_from('<H',entry,26)[0]
    data = chain(cluster)
    if entry[11] & 16:
        assert name != b'BOOTX64 EFI'
    else:
        size = unpack_from('<I',entry,28)[0]
        assert size <= len(data) < size+stride
        data = data[:size]
assert data == (base/'BOOTX64.EFI').read_bytes()
assert unpack_from('<I',image,start+fsinfo*bps+488)[0] == clusters-len(visited)
print('ESP FAT32: /EFI/BOOT/BOOTX64.EFI', len(data), 'bytes', sha256(data).hexdigest())
