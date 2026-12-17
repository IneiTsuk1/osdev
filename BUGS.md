# Known bugs

Bugs found in the "Build your own OS" guide and its example code, with steps to reproduce. Fixed ones stay listed, so the history is clear.

Last review: 2026-12-16, at commit 0d95d20, when the guide had 54 steps. Step numbers below are the current ones (45 steps, after nine pairs of steps were combined in v0.15.0). Bugs 6 to 13 come from an external static review of step 49, checked against the code and fixed or logged on 2026-12-17 (51 steps).

## Open

### 1. Leftover typed input leaks into the next program (steps 28 to 51)

**What happens:** a program that reads only part of a line typed on the keyboard leaves the rest in the kernel's buffer. The next program that reads the keyboard gets those leftover characters first, as if the user had typed them for it.

**Why:** `read_input` in `src/syscall.c` keeps the typed line in `static` variables (`typed`, `typed_length`, `typed_offset`) that belong to no program. Nothing empties them when a program ends.

**To reproduce** (needs a program that reads fewer bytes than a line, which the guide does not ship):

1. In `examples/build-your-own-os/step-45`, add `user/peek3.c`:
   ```c
   #include "syscall.h"
   int main(void) {
       char b[4] = {0};
       read(STDIN, b, 3);
       print("peek3 read: "); print(b); print("\n");
       return 0;
   }
   ```
2. `rm root.img; make root.img; make run`
3. Type `run peek3`, then `abcdefgh` and Enter. It prints `peek3 read: abc`.
4. Type `run upper`. Before you type anything, it prints `DEFGH`: the rest of the line meant for `peek3`.

**Possible fix:** remember which program the line was typed for (`static int typed_for;`, set to the thread's id when a line is read) and, in `read_input`, empty the buffer when a different program reads. That covers every way a program can end (exit, crash, Ctrl+C, `kill`).

**Impact:** low. None of the guide's own programs read part of a line (`cat` and `upper` read until the end of the input).

### 2. QEMU cannot show PCIDs (step 44)

**What happens:** with `make run`, step 44 prints `PCIDs not supported by this CPU`, and `tlb` shows no "kept" CR3 loads.

**Why:** QEMU's TCG emulator does not implement PCIDs (`-cpu ...,+pcid` prints "TCG doesn't support requested feature"). This is a limit of the emulator, not a kernel bug; the page says so.

**To see PCIDs work:** run with hardware acceleration on Linux (`-accel kvm -cpu host`) on a CPU with PCIDs, or in Bochs (the page shows a Bochs run).

### 11. Deliberately unsafe system calls in step 39 (by design)

**What it is:** `buggy_peek` and `buggy_call` in `src/syscall.c` (steps 39 to 51) skip the pointer checks on purpose. The `exploit` and `protect` commands use them to show SMEP and SMAP stopping the kernel from reading or running user memory.

**Status:** kept, not a bug. An external review (2026-12-17) suggested putting them behind a build option. The page explains they exist only to be caught; a real kernel would not have them. If the guide ever gets a "release" build, gate them with a Makefile flag that is off by default.

### 12. Corrupt-disk checks still missing in ext2 and FAT (FAT from step 12, ext2 from step 19)

**What happens:** a hand-made or damaged disk can still hang or crash the kernel in places the directory-entry fix (bug 7) does not cover:
- `ext2_init` divides by `blocks_per_group` and `inodes_per_group` from the superblock without checking they are non-zero, and inode numbers are not checked against `inodes_count` before indexing the group table.
- FAT32 cluster chains (`src/fat.c`) are followed until an end marker, so a chain that loops back on itself never ends.

**To reproduce:** set `s_blocks_per_group` to 0 in `root.img` with a hex editor (offset 1024 + 32), or make a FAT entry point to its own cluster, then boot.

**Possible fix:** check the superblock fields in `ext2_init` and refuse the mount; count clusters while walking a chain and stop after the volume's cluster count.

**Impact:** low. Only disks made by hand trigger it; `mke2fs` and `mkfs.fat` images are fine.

### 13. Smaller hardening ideas from the external review (not done)

- **`pmm_free`** already takes `pmm_lock` and refuses frame 0, frames past the end and double frees, but does not refuse an address that is not page-aligned (it frees the frame that contains it).
- **`vmm.c`** halts the kernel when it runs out of frames for a page table (`next_table`), where it could return an error to the caller.
- **`heap.c`** has no debug checks for a bad or double `kfree` or a damaged block header.
- **ELF `p_align` and offset/address congruence** are not checked. They do not matter here: the loader copies bytes into fresh pages instead of mapping the file, so any alignment works.
- **TCP** (steps 49 to 51) is a teaching stack, not a conformance-tested one. Step 50 covers windows, retransmission, congestion control, zero-window probes and TIME_WAIT, but there is no urgent data, no window scaling or SACK, and sequence checks are simpler than RFC 9293's.
- **Tests and CI:** the guide is tested by building every step and booting it in QEMU by hand (see "How the review was done"). A GitHub Actions job that builds each step and boots a few in QEMU would catch regressions sooner.

## Fixed

### 3. Step 29 said `y` saves on quit, but the editor waits for Enter too

Fixed in the page text on 2026-12-16. `ask` in `src/edit.c` reads keys until Enter, so Ctrl+X, `y` and Enter saves; `y` alone waits, and the next line typed was taken as part of the answer.

**To reproduce (before the fix):** in step 29, `edit notes.txt`, change something, Ctrl+X, `y`, then type `echo one` and Enter. The editor waits for Enter, so it takes `yecho one` as the answer, saves, and `echo one` never runs.

### 4. Step 22's checkpoint left out a command's output

Fixed on 2026-12-16. The log shows each line as it was run, but the second `ls /bin/` (brought back with Up, Up) was missing its output, although `history` listed it.

### 5. Step 43's checkpoint looked like the only possible result

Fixed on 2026-12-16 (a sentence added). When two CPUs are equally idle, `irqbalance` can send an interrupt to either one, so a run may move IRQ 0 to CPU 3 instead of CPU 0.

### 6. ATA range check could wrap (steps 11 to 51)

Fixed on 2026-12-17, found by an external review. `lba + count > sectors` was worked out in 32 bits, so `sector 4294967295` wrapped to 0 and passed the check. Now `(uint64_t)lba + count`. **To reproduce (before):** step 11, `sector 4294967295` read a sector instead of failing; now it prints `Could not read sector 4294967295`.

### 7. ext2 trusted directory entry lengths (steps 19 to 51)

Fixed on 2026-12-17, found by an external review. The directory loops only checked `rec_len >= 8`, so an entry whose `rec_len` ran past the block made `walk_directory` read past the buffer, and `add_entry` could split it and write outside the block. `set_parent` (step 24) wrote to the `..` entry without any check. A new `entry_ok` checks length, alignment, the name length and the end of the block. **To reproduce:** in step 20, set the last root entry's `rec_len` to 4000 with a hex editor, boot, `ls /` and `save /new.txt hi`. Now the damaged entry is skipped, the new file goes into a fresh block, and nothing is written outside it.

### 8. `kmalloc` rounding could wrap for huge sizes (steps 7 to 51)

Fixed on 2026-12-17, found by an external review. `(size + 15) & ~15` wraps to 0 for sizes near `SIZE_MAX`, which would give back a tiny block. Sizes above `SIZE_MAX - 15` now return NULL. No current caller passes such a size; it guards against bad arithmetic in future code.

### 9. ELF loader let segments share a page with different rights, and did not check the entry point (steps 16 to 51)

Fixed on 2026-12-17, found by an external review. The first segment to touch a page set its rights, so a later segment on the same page got the wrong ones (code left writable, or data left executable), and a writable-and-executable segment was accepted. The entry point was never checked. A new `layout_problem` refuses W+X segments, pages shared by segments with different rights, wrapping segments and an entry point outside an executable segment. **To reproduce:** copy `hello.elf` and change its entry to the read-only segment, set the code segment's flags to 7, or move the read-only segment to `0x400800`; `run` now prints `ELF: the entry point is not in an executable segment`, `ELF: a segment is writable and executable` or `ELF: two segments with different rights share a page`. The guide's own programs are unaffected, because `user/linker.ld` page-aligns each segment.

### 10. Raw sector commands could interleave with file system disk access (steps 11 to 51; fixed from step 36)

Fixed from step 36 on 2026-12-17, found by an external review. The file systems are serialized by `fs_lock`, but the shell's `sector` and `write` commands call `ata_read` and `ata_write` directly, so a background program reading files could send its ATA command at the same moment. From step 36 the driver has its own `ata_lock` mutex, held for each whole command. Steps 11 to 35 still have the gap; it needs `sector` or `write` to be used while a background program reads files. Device waits were already bounded (`wait_not_busy` gives up after 10,000,000 polls).

## How the review was done

- Every example folder (`step-2` to `step-45`) was copied out of the repository and built as a reader would: all 44 build with no warnings.
- Every titled code block on every build page was checked against that step's example files.
- Every step was booted in QEMU and given a few commands; none faulted.
- Every page's checkpoint commands were typed into its example and the output compared with the page. The only differences were timings, dates, tick counts and free-memory numbers. The interactive parts (line editing, history, Ctrl+C, Ctrl+D, `cat >`, the editor) were checked by hand.
- After every step that writes to disk, `e2fsck -fn root.img` found no problems, including files large enough to need double-indirect blocks (320 KB).
- A test program called every system call with bad pointers (NULL, kernel addresses, wrapping ranges, read-only pages), huge sizes and bad file numbers. Each returned -1, and the kernel kept running.
- Steps 2, 4, 9 and 12 were also booted under UEFI (OVMF).
