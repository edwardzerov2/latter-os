"""Run the native runtime probes over the QEMU serial console."""
import os
import selectors
import shutil
import subprocess
import sys
import tempfile
import time
from pathlib import Path

image, code, variables = map(Path, sys.argv[1:])
with tempfile.TemporaryDirectory() as temp:
    nvram = Path(temp) / 'vars.fd'
    shutil.copyfile(variables, nvram)
    args = ['qemu-system-x86_64', '-display', 'none', '-serial', 'stdio',
            '-monitor', 'none', '-no-reboot', '-machine', 'pc,usb=off', '-m', os.getenv('QEMU_RAM', '256M'),
            '-drive', f'if=pflash,unit=0,format=raw,readonly=on,file={code}',
            '-drive', f'if=pflash,unit=1,format=raw,file={nvram}',
            '-drive', f'if=none,id=stick,format=raw,readonly=on,file={image}',
            '-device', 'piix3-usb-uhci,id=keys', '-device', 'usb-kbd,bus=keys.0,port=1',
            '-device', 'usb-storage,bus=keys.0,port=2,drive=stick,bootindex=1',
            '-nic', 'none']
    with subprocess.Popen(args, stdin=subprocess.PIPE, stdout=subprocess.PIPE) as vm:
        try:
            with selectors.DefaultSelector() as events:
                events.register(vm.stdout, selectors.EVENT_READ)
                pending = bytearray()

                def expect(marker):
                    deadline = time.monotonic() + 25
                    while marker not in pending:
                        if not events.select(max(0, deadline - time.monotonic())):
                            raise TimeoutError(bytes(pending[-500:]))
                        chunk = os.read(vm.stdout.fileno(), 4096)
                        if not chunk:
                            raise EOFError(bytes(pending[-500:]))
                        pending.extend(chunk)
                    del pending[:pending.index(marker) + len(marker)]

                def send(data):
                    vm.stdin.write(data)
                    vm.stdin.flush()

                expect(b'latter> ')
                send(b'lab\r')
                expect(b'console nativo')
                expect(b'latter> ')
                for command, result in [
                    (b'ctest', b'C heap OK'), (b'sched', b'Scheduler OK'),
                    (b'inttest', b'INT F1 OK'), (b'vmtest', b'VM alias OK'),
                    (b'ramtest', b'RAM 4 KiB: OK'), (b'inttest', b'INT F1 OK'),
                    (b'vmtest', b'VM alias OK'), (b'sched', b'Scheduler OK')
                ]:
                    print(command.decode(), flush=True)
                    send(command + b'\r')
                    expect(result)
                    expect(b'latter> ')
        finally:
            vm.terminate()
print('Runtime OK: C, scheduler, IDT, CR3 and return to shell')
