# PeachOS secure syscall project

This upgrade adds three system calls to the existing 32-bit `int 0x80` interface and gives `sum` and `print` checked access to user memory. It keeps the kernel's pages supervisor-only in the user task's page tables.

## Build and run the live demo

Use Linux with Make, Python 3, NASM, QEMU, and either the original `i686-elf-gcc` and `i686-elf-ld` toolchain or x86 GCC and binutils that support 32-bit output. For native GCC on Debian or Ubuntu, install `gcc-multilib` along with `make`, `binutils`, `nasm`, `python3`, and `qemu-system-x86`.

```sh
make -B CROSS=
qemu-system-i386 -m 128 -drive file=bin/os.bin,format=raw
```

For the original cross-toolchain, run `make -B` or `bash build.sh` from the checkout. The forced rebuild refreshes the prebuilt objects committed in the original repository. Image creation uses Python and requires no mount or root access. QEMU should show nine PASS lines, ending with “Demo complete.”

## What changed

| EAX on entry | Call | Result in EAX |
| --- | --- | --- |
| 0 | `sum(a, b)` | 32-bit sum |
| 1 | `print(string)` | zero after printing a NUL-terminated string |
| 2 | `write(buffer, length)` | exact number of bytes written |
| 3 | `getpid()` | ID of the calling process |
| 4 | `checksum(buffer, length)` | sum of unsigned byte values |

Place the first argument at the top of the user stack. The kernel returns `-2` for invalid arguments and `-7` for an unknown syscall. The length-based calls accept 0–1,024 bytes. A zero-length buffer is never read. The `print` limit includes the terminator.

- `src/idt/idt.c` and `src/idt/idt.asm` handle the entry, command lookup, user-callable gate, and return value.
- `src/task/task.c` and `src/memory/paging/paging.c` implement the user-memory checks. They check both paging levels, resolve each user page into the kernel identity map, and keep the kernel page table active during the copy. The task starts with supervisor-only default page entries. The loader marks the app and stack pages user-accessible.
- `src/isr80h/io.c` shares the same size and copy checks between `write` and `checksum`. `print` requires a terminator. Console output starts after the copy succeeds. The checksum illustrates reading a user buffer for computation.
- `src/isr80h/misc.c` validates `sum` arguments and gets the process ID from the kernel-owned process object.

## 15-minute presentation

| Time | What to say and show |
| --- | --- |
| 0:00–2:00 | Introduce the original PeachOS interface and its two existing calls. Explain the user/kernel privilege boundary and the team's objective. |
| 2:00–5:00 | Trace `int 0x80` from the assembly wrapper to the C dispatcher. Show how EAX selects the call and receives its result. Explain why only the syscall gate is user-callable. |
| 5:00–8:30 | Walk through the checked stack read and the page-by-page buffer copy. Explain how the user-access bit differs for program, stack, and kernel mappings. Have the teammate who worked on this area explain their own changes. |
| 8:30–11:00 | Explain the three new calls. Cover why `write` commits output only after the complete copy, why `checksum` shares that helper, and where `getpid` finds the caller's ID. Have the teammate who worked on these handlers explain their changes. |
| 11:00–14:00 | Boot QEMU. Point out the five-byte write, the checksum across two pages, the oversized and unterminated input rejections, and the final successful print. The assembly checks the return values before showing PASS. |
| 14:00–15:00 | Show the benchmark method and results. State one limitation of emulator timing and summarize the scope of the protection. |

Use your actual contribution split in the walkthrough and recording.

## Performance evaluation

`programs/blank/benchmark.asm` warms up with 1,000 valid `sum` calls, then times five batches of 10,000 calls using the guest's timestamp counter. It verifies each result and prints each elapsed batch count in hexadecimal after timing it. Divide each count by 10,000 and take the median. The loops include the call setup and return-value check, and the timing excludes console writes.

Example measurement using QEMU 10.0.13 with TCG and identical GCC 14.2, disk layout, and benchmark program for both kernels. Results are guest TSC ticks per call.

| Kernel | Samples | Median |
| --- | --- | ---: |
| Original `4420f01` | 62,300 · 61,526 · 59,715 · 62,964 · 60,871 | 61,526 |
| Upgraded | 26,215 · 23,523 · 22,983 · 23,788 · 22,907 | 23,523 |

The original `sum` switches page tables for each argument read. The upgraded version reads both values in one checked copy under the kernel page table. Emulator timing is sensitive to the host and QEMU settings. Use the same settings for both runs and report your own samples.

To run the benchmark for the upgraded kernel:

```sh
make -B CROSS= DEMO_SOURCE=benchmark.asm
qemu-system-i386 -m 128 -drive file=bin/os.bin,format=raw
```

To reproduce the baseline, build the original source with the same compiler flags in a separate checkout. Use the upgraded Makefile for the baseline kernel target and place that kernel in an image with the upgraded boot sector and the same benchmark `blank.bin`:

```sh
# From this checkout, after the benchmark build above.
git worktree add --detach ../peachos-baseline 4420f01
cp Makefile ../peachos-baseline/Makefile
make -BC ../peachos-baseline bin/kernel.bin CROSS=
python3 scripts/make-image.py /tmp/peachos-baseline.img bin/boot.bin \
    ../peachos-baseline/bin/kernel.bin hello.txt programs/blank/blank.bin
qemu-system-i386 -m 128 -drive file=/tmp/peachos-baseline.img,format=raw
```

Run `make -B CROSS=` again to restore the live-demo program.
