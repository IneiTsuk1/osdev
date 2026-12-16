# Build your own OS: finished code

The finished code for each step of the "Build your own OS" guide on the site
(`/build`). Use it to compare with your own files when something does not work.

| Folder | State after |
| --- | --- |
| `step-2` | Step 2: Boot your kernel (paints the screen blue) |
| `step-3` | Step 3: Print messages over serial |
| `step-4` | Step 4: Draw text on the screen |
| `step-5` | Step 5: Load your own GDT |
| `step-6` | Step 6: Catch CPU exceptions |
| `step-7` | Step 7: Read the memory map |
| `step-8` | Step 8: Allocate physical frames |
| `step-9` | Step 9: Build your page tables |
| `step-10` | Step 10: Add a kernel heap |
| `step-11` | Step 11: Handle hardware interrupts (prints keyboard scancodes) |
| `step-12` | Step 12: Count time with a timer |
| `step-13` | Step 13: Read the keyboard (a small command shell) |
| `step-14` | Step 14: Find devices on the PCI bus |
| `step-15` | Step 15: Read and write the disk |
| `step-16` | Step 16: Read files from a FAT32 disk (`disk/` holds the files put on it) |
| `step-17` | Step 17: Create kernel threads |
| `step-18` | Step 18: Schedule threads with the timer |
| `step-19` | Step 19: Sleep, wait and lock |
| `step-20` | Step 20: Run code in user mode |
| `step-21` | Step 21: Add system calls |
| `step-22` | Step 22: Run programs from the disk (`user/` holds the programs) |
| `step-23` | Step 23: Give each program its own memory |
| `step-24` | Step 24: Add a virtual file system |
| `step-25` | Step 25: Read an ext2 disk (`root/` holds the files for the ext2 disk) |
| `step-26` | Step 26: Write files to ext2 |
| `step-27` | Step 27: Let programs use files |
| `step-28` | Step 28: Edit the command line (extra: a better terminal) |
| `step-29` | Step 29: Know where you are |
| `step-30` | Step 30: Work with files and text |
| `step-31` | Step 31: Connect commands |
| `step-32` | Step 32: Chain and redirect (extra: a Unix-style shell) |
| `step-33` | Step 33: Use variables |
| `step-34` | Step 34: Give programs standard input and output |
| `step-35` | Step 35: Edit text on the screen (extra: bigger tools) |
| `step-36` | Step 36: Link files |
| `step-37` | Step 37: Pack files with tar |
| `step-38` | Step 38: Wake the other CPUs (advanced: use every CPU) |
| `step-39` | Step 39: Give each CPU its own data |
| `step-40` | Step 40: Give each CPU a timer |
| `step-41` | Step 41: Schedule threads on every CPU |
| `step-42` | Step 42: Give each CPU its own run queue |
| `step-43` | Step 43: Sleep while waiting for a lock |
| `step-44` | Step 44: Route interrupts with the I/O APIC |
| `step-45` | Step 45: Shoot down stale TLB entries |
| `step-46` | Step 46: Stop the kernel using user memory (advanced: protect the kernel) |
| `step-47` | Step 47: Put guard pages under kernel stacks |
| `step-48` | Step 48: Catch stack smashing with canaries |
| `step-49` | Step 49: Put each program's stack somewhere new |
| `step-50` | Step 50: Send interrupts as messages with MSI |
| `step-51` | Step 51: Give each queue its own interrupt |
| `step-52` | Step 52: Balance interrupts across CPUs |
| `step-53` | Step 53: Keep the TLB warm with PCIDs |
| `step-54` | Step 54: Handle NMIs safely |

Step 1 only installs tools, so it has no folder.

## Running a step

Two files come from other projects and are not stored here. Download them
into the step's folder first, exactly as step 1 and step 4 of the guide do:

```bash
cd step-6
curl -L https://github.com/Limine-Bootloader/Limine/releases/latest/download/limine-binary.tar.gz | tar -xz
make -C limine-binary
curl -L -o src/limine.h https://raw.githubusercontent.com/Limine-Bootloader/limine-protocol/trunk/include/limine.h
curl -L -o src/font8x8_basic.h https://raw.githubusercontent.com/dhepper/font8x8/master/font8x8_basic.h   # step 4 onwards
make run
```

From step 15 on, `make run` also creates `disk.img`, the virtual hard disk.
Step 16 onwards needs `mkfs.fat` and `mcopy` for that (`sudo apt install dosfstools mtools`).
From step 25 on, `make run` also creates `root.img`, an ext2 disk, with `mke2fs`
from e2fsprogs 1.43 or newer. If it is not on your `PATH` (it lives in `/sbin`),
run `make MKE2FS=/sbin/mke2fs run`.

Every step was built with Clang 18, ld.lld and NASM, and booted in QEMU with
both BIOS (SeaBIOS) and UEFI (OVMF) firmware.

## Licences

The example code here is part of this repository. `limine.h`, the Limine files
in `limine-binary` and `font8x8_basic.h` come from other projects and keep their
own licences: see `limine-binary/LICENSE`, the limine-protocol repository, and
the font8x8 repository (public domain).
