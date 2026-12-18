"""Package the removable-media tree and the raw image as separate options."""
from hashlib import sha256
from pathlib import Path
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED

folder = Path('build/usb')
files = {
    'EFI/BOOT/BOOTX64.EFI': folder/'BOOTX64.EFI',
    'latter-uefi.img': folder/'latter-uefi.img',
    'LEIA-ME.md': Path('docs/usb.md'),
}
sums = []
with ZipFile(folder/'Latter-USB.zip','w') as archive:
    for name, path in files.items():
        data = path.read_bytes()
        sums.append(f'{sha256(data).hexdigest()}  {name}\n')
        archive.writestr(ZipInfo(name), data, ZIP_DEFLATED, compresslevel=9)
    archive.writestr(ZipInfo('SHA256SUMS'), ''.join(sums))
