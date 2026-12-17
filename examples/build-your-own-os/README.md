# Build your own OS: finished code

The finished code for each step of the "Build your own OS" guide on the site
(`/build`). Use it to compare with your own files when something does not work.

| Folder | State after |
| --- | --- |
| `step-2` | Step 2: Boot your kernel (paints the screen blue) |
| `step-3` | Step 3: Print to serial and the screen |
| `step-4` | Step 4: Set up the GDT and catch exceptions |
| `step-5` | Step 5: Find and allocate physical memory |
| `step-6` | Step 6: Build your page tables |
| `step-7` | Step 7: Add a kernel heap |
| `step-8` | Step 8: Handle hardware interrupts and count time |
| `step-9` | Step 9: Read the keyboard (a small command shell) |
| `step-10` | Step 10: Find devices on the PCI bus |
| `step-11` | Step 11: Read and write the disk |
| `step-12` | Step 12: Read files from a FAT32 disk (`disk/` holds the files put on it) |
| `step-13` | Step 13: Create and schedule kernel threads |
| `step-14` | Step 14: Sleep, wait and lock |
| `step-15` | Step 15: Enter user mode and add system calls |
| `step-16` | Step 16: Run programs from the disk (`user/` holds the programs) |
| `step-17` | Step 17: Give each program its own memory |
| `step-18` | Step 18: Add a virtual file system |
| `step-19` | Step 19: Read an ext2 disk (`root/` holds the files for the ext2 disk) |
| `step-20` | Step 20: Write files to ext2 |
| `step-21` | Step 21: Let programs use files |
| `step-22` | Step 22: Edit the command line (extra: a better terminal) |
| `step-23` | Step 23: Know where you are |
| `step-24` | Step 24: Work with files and text |
| `step-25` | Step 25: Connect commands |
| `step-26` | Step 26: Chain and redirect (extra: a Unix-style shell) |
| `step-27` | Step 27: Use variables |
| `step-28` | Step 28: Give programs standard input and output |
| `step-29` | Step 29: Edit text on the screen (extra: bigger tools) |
| `step-30` | Step 30: Link files |
| `step-31` | Step 31: Pack files with tar |
| `step-32` | Step 32: Wake the other CPUs (advanced: use every CPU) |
| `step-33` | Step 33: Give each CPU a timer |
| `step-34` | Step 34: Schedule threads on every CPU |
| `step-35` | Step 35: Give each CPU its own run queue |
| `step-36` | Step 36: Sleep while waiting for a lock |
| `step-37` | Step 37: Route interrupts with the I/O APIC |
| `step-38` | Step 38: Shoot down stale TLB entries |
| `step-39` | Step 39: Stop the kernel using user memory (advanced: protect the kernel) |
| `step-40` | Step 40: Guard kernel stacks |
| `step-41` | Step 41: Put each program's stack somewhere new |
| `step-42` | Step 42: Send interrupts as messages with MSI and MSI-X |
| `step-43` | Step 43: Balance interrupts across CPUs |
| `step-44` | Step 44: Keep the TLB warm with PCIDs |
| `step-45` | Step 45: Handle NMIs safely |
| `step-46` | Step 46: Send and receive network frames (`ifconfig`, `arp`; ARP answers expire after a minute) |
| `step-47` | Step 47: Ping other machines (`ping`, `arp -d`; frames wait for ARP answers) |
| `step-48` | Step 48: Send UDP and get an address with DHCP (`dhcp`, `udpsend`, `host`, echo on port 7, ICMP port unreachable) |
| `step-49` | Step 49: Serve web pages over TCP (`netstat`, a web server on port 80; `root/www` holds the pages) |
| `step-50` | Step 50: Make TCP fast and complete (`fetch`; sliding window, congestion control, TIME_WAIT) |
| `step-51` | Step 51: Give programs sockets (socket system calls; `httpd`, `get` and `nslookup` are user programs) |
| `step-52` | Step 52: Draw fast with a back buffer (`gfx`, `gfx balls [N] [dirty]`) |
| `step-53` | Step 53: Add a mouse pointer (PS/2 mouse on IRQ 12; `paint`) |
| `step-54` | Step 54: Show pictures with transparency (BMP files, alpha; `view`; `root/pictures`) |
| `step-55` | Step 55: Build a desktop with windows (`desktop`, `windows`; the shell in a terminal window) |
| `step-56` | Step 56: Let programs open windows (window, draw and event system calls; `sketch` and `bounce`) |

Step 1 only installs tools, so it has no folder.

The pictures in `root/pictures` (steps 54 to 56) are drawn by `tools/make_pictures.py`; run `python3 tools/make_pictures.py OUTDIR` to make them again.

## Running a step

Two files come from other projects and are not stored here. Download them
into the step's folder first, exactly as step 1 and step 3 of the guide do:

```bash
cd step-4
curl -L https://github.com/Limine-Bootloader/Limine/releases/latest/download/limine-binary.tar.gz | tar -xz
make -C limine-binary
curl -L -o src/limine.h https://raw.githubusercontent.com/Limine-Bootloader/limine-protocol/trunk/include/limine.h
curl -L -o src/font8x8_basic.h https://raw.githubusercontent.com/dhepper/font8x8/master/font8x8_basic.h   # step 3 onwards
make run
```

From step 11 on, `make run` also creates `disk.img`, the virtual hard disk.
Step 12 onwards needs `mkfs.fat` and `mcopy` for that (`sudo apt install dosfstools mtools`).
From step 19 on, `make run` also creates `root.img`, an ext2 disk, with `mke2fs`
from e2fsprogs 1.43 or newer. If it is not on your `PATH` (it lives in `/sbin`),
run `make MKE2FS=/sbin/mke2fs run`.

Every step was built with Clang 18, ld.lld and NASM, and booted in QEMU with
both BIOS (SeaBIOS) and UEFI (OVMF) firmware.

## Licences

The example code here is part of this repository. `limine.h`, the Limine files
in `limine-binary` and `font8x8_basic.h` come from other projects and keep their
own licences: see `limine-binary/LICENSE`, the limine-protocol repository, and
the font8x8 repository (public domain).
