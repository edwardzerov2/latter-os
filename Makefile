.DEFAULT_GOAL := usb
.DELETE_ON_ERROR:
LATTER_DIR ?= ../latter
LATTERC ?= $(LATTER_DIR)/build/stage1
PYTHON ?= python3
.PHONY: usb all clean test test-usb qemu-usb compiler
all: usb
usb: build/usb/Latter-USB.zip

compiler:
	@if ! test -x "$(LATTERC)"; then \
		if test -f "$(LATTER_DIR)/Makefile"; then $(MAKE) -C "$(LATTER_DIR)" stage1; fi; \
	fi
	@test -x "$(LATTERC)" || { echo 'Configure LATTER_DIR ou LATTERC conforme o README.' >&2; exit 1; }

# Rebuild when a different compiler is selected, even if its timestamp is older.
build/usb/BOOTX64.EFI: compiler kernel/kernel.ltr $(wildcard kernel/*.s kernel/*.inc)
	mkdir -p build/usb
	"$(LATTERC)" < kernel/kernel.ltr > build/usb/kernel.s
	as --64 -o build/usb/kernel.o build/usb/kernel.s
	ld -mi386pep --image-base 0x400000 --subsystem 10 --entry efi_main \
		--no-insert-timestamp --enable-reloc-section --strip-all -o $@ build/usb/kernel.o

build/usb/latter-uefi.img: build/usb/BOOTX64.EFI tools/usb_image.py
	$(PYTHON) tools/usb_image.py $<
	cd build/usb && sha256sum BOOTX64.EFI latter-uefi.img > SHA256SUMS

build/usb/Latter-USB.zip: build/usb/latter-uefi.img docs/usb.md tools/usb_zip.py
	$(PYTHON) tools/usb_zip.py

test-usb: usb
	$(PYTHON) tests/uefi/disk.py
	$(CC) -std=c11 -O2 -Wall -Wextra -Werror -o build/usb/check tests/uefi/host.c
	build/usb/check

qemu-usb: usb
	@test -r "$(OVMF)" || { echo 'Indique o arquivo de firmware em OVMF=/caminho/OVMF_CODE.fd'; exit 1; }
	qemu-system-x86_64 -machine q35 -m 256 -bios "$(OVMF)" -nic none \
		-drive if=none,id=stick,format=raw,readonly=on,file=build/usb/latter-uefi.img \
		-device qemu-xhci -device usb-storage,drive=stick,bootindex=1 -serial stdio

test: test-usb

clean:
	rm -rf build
