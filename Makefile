.DEFAULT_GOAL := usb
.DELETE_ON_ERROR:
LATTER_DIR ?= ../latter
LATTERC ?= $(LATTER_DIR)/build/stage1
PYTHON ?= python3
USB_IMAGE ?= build/usb/latter-uefi.img
QEMU_RAM ?= 256M
.PHONY: usb all clean test test-usb qemu-usb qemu-usb-32g test-image-32g compiler
all: usb
usb: compiler build/usb/Latter-USB.zip

compiler:
	@if ! test -x "$(LATTERC)"; then \
		if test -f "$(LATTER_DIR)/Makefile"; then $(MAKE) -C "$(LATTER_DIR)" stage1; fi; \
	fi
	@test -x "$(LATTERC)" || { echo 'Configure LATTER_DIR ou LATTERC conforme o README.' >&2; exit 1; }

RUNTIME = build/usb/dg.o build/usb/display.o build/usb/lib.o build/usb/tasks.o build/usb/check.o build/usb/switch.o build/usb/x86.o
KFLAGS = -O2 -Wall -Wextra -Werror -ffreestanding -fpie -fno-stack-protector -fno-asynchronous-unwind-tables -fno-ident -mno-red-zone -mgeneral-regs-only
build/usb/%.o: runtime/%.c runtime/latter.h
	mkdir -p build/usb
	$(CC) $(KFLAGS) -c $< -o $@
build/usb/switch.o: runtime/switch.s
	mkdir -p build/usb
	as --64 -o $@ $<

.PHONY: test-runtime
test-runtime:
	mkdir -p build/usb
	$(CC) $(KFLAGS) $(foreach symbol,malloc free calloc realloc memset memcpy memmove memcmp strlen strcmp,-D$(symbol)=lt_$(symbol)) -o build/usb/runtime-test tests/runtime.c runtime/lib.c runtime/tasks.c runtime/check.c runtime/switch.s
	build/usb/runtime-test

# Rebuild when a different compiler is selected, even if its timestamp is older.
build/usb/devices.o: drivers/devices.c drivers/io.h drivers/pc.h drivers/memory.h drivers/types.h drivers/net.h drivers/usb.h drivers/block.h drivers/fat32.h drivers/storage.h
	mkdir -p build/usb
	$(CC) -O2 -Wall -Wextra -Werror -ffreestanding -fpie -fno-stack-protector -fno-asynchronous-unwind-tables -fno-ident -mno-red-zone -mgeneral-regs-only -c $< -o $@

$(LATTERC):
	$(MAKE) -C "$(LATTER_DIR)" stage1

build/usb/native.bin: $(LATTER_DIR)/examples/snake.ltr $(LATTERC) apps/runtime.s apps/flat.ld
	mkdir -p build/usb
	sed '1s/^Dear Main,/Dear Kernel,/' $< > build/usb/native.ltr
	"$(LATTERC)" < build/usb/native.ltr > build/usb/native-generated.s
	sed '1s|"kernel/platform.s"|"apps/runtime.s"|' build/usb/native-generated.s > build/usb/native.s
	as --64 -o build/usb/native.o build/usb/native.s
	ld -T apps/flat.ld --oformat=binary -o $@ build/usb/native.o

build/usb/BOOTX64.EFI: build/usb/native.bin ../latter/compiler/mailman.ltr kernel/kernel.ltr $(wildcard kernel/*.s kernel/*.inc) build/usb/devices.o $(RUNTIME)
	mkdir -p build/usb
	"$(LATTERC)" < kernel/kernel.ltr > build/usb/kernel.s
	as --64 -o build/usb/kernel.o build/usb/kernel.s
	ld -mi386pep --image-base 0x400000 --subsystem 10 --entry efi_main \
		--no-insert-timestamp --enable-reloc-section --strip-all -o $@ build/usb/kernel.o build/usb/devices.o $(RUNTIME)

build/usb/GAMES/SNAKE.EFI: build/usb/native.bin ../latter/compiler/mailman.ltr ../latter/examples/snake.ltr $(wildcard kernel/*.s kernel/*.inc) build/usb/devices.o $(RUNTIME)
	mkdir -p build/usb/GAMES
	sed '1s/^Dear Main,/Dear Kernel,/' ../latter/examples/snake.ltr > build/usb/snake-kernel.ltr
	"$(LATTERC)" < build/usb/snake-kernel.ltr > build/usb/snake.s
	as --64 -o build/usb/snake.o build/usb/snake.s
	ld -mi386pep --image-base 0x400000 --subsystem 10 --entry efi_main \
		--no-insert-timestamp --enable-reloc-section --strip-all -o $@ build/usb/snake.o build/usb/devices.o $(RUNTIME)

build/usb/latter-uefi.img: build/usb/BOOTX64.EFI build/usb/GAMES/SNAKE.EFI tools/usb_image.py
	$(PYTHON) tools/usb_image.py build/usb/BOOTX64.EFI build/usb/GAMES/SNAKE.EFI
	cd build/usb && sha256sum BOOTX64.EFI GAMES/SNAKE.EFI latter-uefi.img > SHA256SUMS

build/usb/Latter-USB.zip: build/usb/latter-uefi.img docs/usb.md docs/usb.pt.md docs/usb.es.md tools/usb_zip.py
	$(PYTHON) tools/usb_zip.py

test-usb: usb test-runtime
	$(PYTHON) tests/uefi/disk.py
	$(CC) -std=c11 -O2 -Wall -Wextra -Werror -o build/usb/check tests/uefi/host.c
	build/usb/check
	build/usb/check lab
	$(CC) -no-pie -std=c11 -O2 -Wall -Wextra -Werror -o build/usb/devices-test tests/devices.c
	build/usb/devices-test
	$(CC) -std=c11 -O2 -Wall -Wextra -Werror -o build/usb/memory-test tests/memory.c
	build/usb/memory-test
	$(CC) -std=c11 -O2 -Wall -Wextra -Werror -o build/usb/fat32-test tests/fat32.c
	build/usb/fat32-test
	$(CC) -o build/usb/screen-test tests/screen.s
	build/usb/screen-test
	printf '.section .rodata\n.global glyphs\nglyphs:\n.include "kernel/font.inc"\n.section .note.GNU-stack,"",@progbits\n' | as --64 -o build/usb/font.o
	$(CC) -O2 -Wall -Wextra -Werror -o build/usb/display-test tests/display.c build/usb/font.o
	build/usb/display-test
	$(CC) -O2 -Wall -Wextra -Werror -o build/usb/dg-test tests/dg.c build/usb/font.o
	build/usb/dg-test
	$(CC) -std=c11 -O2 -Wall -Wextra -Werror -o build/usb/gamefile-test tests/gamefile.c
	build/usb/gamefile-test build/usb/latter-uefi.img build/usb/GAMES/SNAKE.EFI

qemu-usb: usb
	@test -r "$(OVMF)" || { echo 'Indique o arquivo de firmware em OVMF=/caminho/OVMF_CODE.fd'; exit 1; }
	qemu-system-x86_64 -machine q35 -m "$(QEMU_RAM)" -bios "$(OVMF)" -nic none \
		-drive if=none,id=stick,format=raw,file="$(USB_IMAGE)" \
		-device qemu-xhci -device usb-storage,drive=stick,bootindex=1 -serial stdio

build/usb/latter-uefi-32g.img: build/usb/BOOTX64.EFI build/usb/GAMES/SNAKE.EFI tools/usb_image.py
	$(PYTHON) tools/usb_image.py build/usb/BOOTX64.EFI build/usb/GAMES/SNAKE.EFI build/usb/latter-uefi-32g.img 28610

test-image-32g: usb build/usb/latter-uefi-32g.img
	$(PYTHON) tests/uefi/disk.py build/usb/latter-uefi-32g.img

qemu-usb-32g: usb build/usb/latter-uefi-32g.img
	$(PYTHON) tests/uefi/disk.py build/usb/latter-uefi-32g.img
	@test -r "$(OVMF)" || { echo 'Indique OVMF=/caminho/OVMF.4m.fd'; exit 1; }
	qemu-system-x86_64 -machine q35 -m "$(QEMU_RAM)" -bios "$(OVMF)" -nic none \
		-drive if=none,id=stick,format=raw,file=build/usb/latter-uefi-32g.img \
		-device qemu-xhci -device usb-storage,drive=stick,bootindex=1 -serial stdio

test: test-usb

clean:
	rm -rf build

.PHONY: qemu-lab
qemu-lab: usb
	@test -r "$(OVMF)" -a -r "$(OVMF_VARS)" || { echo 'Defina OVMF e OVMF_VARS conforme o README'; exit 1; }
	@set -eu; work=$$(mktemp -d); trap 'rm -rf "$$work"' EXIT; \
	cp "$(OVMF_VARS)" "$$work/vars.fd"; chmod u+w "$$work/vars.fd"; \
	qemu-system-x86_64 -machine pc,usb=off -m "$(QEMU_RAM)" -no-reboot \
		-drive if=pflash,unit=0,format=raw,readonly=on,file="$(OVMF)" \
		-drive if=pflash,unit=1,format=raw,file="$$work/vars.fd" \
		-drive if=none,id=stick,format=raw,file="$(USB_IMAGE)" \
		-device piix3-usb-uhci,id=keys \
		-device usb-kbd,bus=keys.0,port=1 \
		-device usb-storage,bus=keys.0,port=2,drive=stick,bootindex=1 \
		-netdev user,id=lan -device e1000,netdev=lan -serial stdio

.PHONY: test-native-snake
test-native-snake: usb
	$(PYTHON) tests/uefi/native_snake.py "$(USB_IMAGE)" "$(OVMF)" "$(OVMF_VARS)"

.PHONY: test-native-runtime
test-native-runtime: usb
	@test -r "$(OVMF)" -a -r "$(OVMF_VARS)" || { echo 'Defina OVMF e OVMF_VARS'; exit 1; }
	QEMU_RAM="$(QEMU_RAM)" $(PYTHON) tests/uefi/runtime.py "$(USB_IMAGE)" "$(OVMF)" "$(OVMF_VARS)"

.PHONY: check-dg-api
check-dg-api:
	mkdir -p build/usb
	$(CC) $(KFLAGS) -DLATTER_DG_ENGINE -DDOOMGENERIC_RESX=320 -DDOOMGENERIC_RESY=200 -I"$(DG_INCLUDE)" -c runtime/dg.c -o build/usb/dg-api.o
