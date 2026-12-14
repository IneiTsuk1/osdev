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

Step 1 only installs tools, so it has no folder.

## Running a step

Two files come from other projects and are not stored here. Download them
into the step's folder first, exactly as step 1 and step 4 of the guide do:

```bash
cd step-6
curl -L https://github.com/Limine-Bootloader/Limine/releases/latest/download/limine-binary.tar.gz | tar -xz
make -C limine-binary
curl -L -o src/limine.h https://raw.githubusercontent.com/Limine-Bootloader/limine-protocol/trunk/include/limine.h
curl -L -o src/font8x8_basic.h https://raw.githubusercontent.com/dhepper/font8x8/master/font8x8_basic.h   # steps 4 to 6
make run
```

Every step was built with Clang 18, ld.lld and NASM, and booted in QEMU with
both BIOS (SeaBIOS) and UEFI (OVMF) firmware.

## Licences

The example code here is part of this repository. `limine.h`, the Limine files
in `limine-binary` and `font8x8_basic.h` come from other projects and keep their
own licences: see `limine-binary/LICENSE`, the limine-protocol repository, and
the font8x8 repository (public domain).
