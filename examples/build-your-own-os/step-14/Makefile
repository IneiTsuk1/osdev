# ---- Tools ------------------------------------------------------------------
CC     := clang
LD     := ld.lld
AS     := nasm

# ---- Flags ------------------------------------------------------------------
CFLAGS := --target=x86_64-unknown-none-elf -std=gnu11 -O2 -g \
          -Wall -Wextra \
          -ffreestanding -fno-stack-protector -fno-stack-check \
          -fno-pic -fno-pie -mcmodel=kernel -mno-red-zone \
          -mno-80387 -mno-mmx -mno-sse -mno-sse2
LDFLAGS := -nostdlib -static -z max-page-size=0x1000 -T linker.ld
ASFLAGS := -f elf64 -g -F dwarf

# ---- Files ------------------------------------------------------------------
SOURCES := $(wildcard src/*.c) $(wildcard src/*.asm)
OBJECTS := $(patsubst src/%,build/%.o,$(SOURCES))

.PHONY: all run debug clean
all: myos.iso

build/%.c.o: src/%.c $(wildcard src/*.h)
	@mkdir -p build
	$(CC) $(CFLAGS) -c $< -o $@

build/%.asm.o: src/%.asm
	@mkdir -p build
	$(AS) $(ASFLAGS) $< -o $@

build/kernel: $(OBJECTS) linker.ld
	$(LD) $(LDFLAGS) $(OBJECTS) -o $@

myos.iso: build/kernel limine.conf
	rm -rf iso_root
	mkdir -p iso_root/boot/limine iso_root/EFI/BOOT
	cp build/kernel iso_root/boot/kernel
	cp limine.conf limine-binary/limine-bios.sys limine-binary/limine-bios-cd.bin \
	   limine-binary/limine-uefi-cd.bin iso_root/boot/limine/
	cp limine-binary/BOOTX64.EFI iso_root/EFI/BOOT/
	xorriso -as mkisofs -R -r -J -b boot/limine/limine-bios-cd.bin \
	   -no-emul-boot -boot-load-size 4 -boot-info-table \
	   --efi-boot boot/limine/limine-uefi-cd.bin -efi-boot-part --efi-boot-image \
	   --protective-msdos-label iso_root -o $@
	./limine-binary/limine bios-install $@
	rm -rf iso_root

# The disk: a 64 MiB FAT32 image holding everything in the disk/ folder,
# attached to an IDE controller.
DISKFLAGS := -device piix3-ide,id=piix \
             -drive id=disk,file=disk.img,format=raw,if=none \
             -device ide-hd,drive=disk,bus=piix.0
QEMUFLAGS := -M q35 -m 256M -cdrom myos.iso -serial stdio -no-reboot -boot d $(DISKFLAGS)

DISK_FILES := $(shell find disk -type f)

disk.img: $(DISK_FILES)
	rm -f disk.img
	dd if=/dev/zero of=disk.img bs=1M count=64
	mkfs.fat -F 32 -s 1 -n MYOS disk.img
	mcopy -s -i disk.img disk/* ::/

run: myos.iso disk.img
	qemu-system-x86_64 $(QEMUFLAGS)

debug: myos.iso disk.img
	qemu-system-x86_64 $(QEMUFLAGS) -d int,cpu_reset -no-shutdown

clean:
	rm -rf build myos.iso iso_root
