# Known bugs

Bugs found in the "Build your own OS" guide and its example code, with steps to reproduce. Fixed ones stay listed, so the history is clear.

Last review: 2026-12-16, at commit 0d95d20, when the guide had 54 steps. Step numbers below are the current ones (45 steps, after nine pairs of steps were combined in v0.15.0).

## Open

### 1. Leftover typed input leaks into the next program (steps 28 to 49)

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

## Fixed

### 3. Step 29 said `y` saves on quit, but the editor waits for Enter too

Fixed in the page text on 2026-12-16. `ask` in `src/edit.c` reads keys until Enter, so Ctrl+X, `y` and Enter saves; `y` alone waits, and the next line typed was taken as part of the answer.

**To reproduce (before the fix):** in step 29, `edit notes.txt`, change something, Ctrl+X, `y`, then type `echo one` and Enter. The editor waits for Enter, so it takes `yecho one` as the answer, saves, and `echo one` never runs.

### 4. Step 22's checkpoint left out a command's output

Fixed on 2026-12-16. The log shows each line as it was run, but the second `ls /bin/` (brought back with Up, Up) was missing its output, although `history` listed it.

### 5. Step 43's checkpoint looked like the only possible result

Fixed on 2026-12-16 (a sentence added). When two CPUs are equally idle, `irqbalance` can send an interrupt to either one, so a run may move IRQ 0 to CPU 3 instead of CPU 0.

## How the review was done

- Every example folder (`step-2` to `step-45`) was copied out of the repository and built as a reader would: all 44 build with no warnings.
- Every titled code block on every build page was checked against that step's example files.
- Every step was booted in QEMU and given a few commands; none faulted.
- Every page's checkpoint commands were typed into its example and the output compared with the page. The only differences were timings, dates, tick counts and free-memory numbers. The interactive parts (line editing, history, Ctrl+C, Ctrl+D, `cat >`, the editor) were checked by hand.
- After every step that writes to disk, `e2fsck -fn root.img` found no problems, including files large enough to need double-indirect blocks (320 KB).
- A test program called every system call with bad pointers (NULL, kernel addresses, wrapping ranges, read-only pages), huge sizes and bad file numbers. Each returned -1, and the kernel kept running.
- Steps 2, 4, 9 and 12 were also booted under UEFI (OVMF).
