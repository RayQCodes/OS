# PeachOS Phase 3 — Secure syscall interface

This project upgrades the original 32-bit PeachOS kernel. The kernel now checks the arguments a user program passes to a syscall and keeps its own pages supervisor-only. The upgrade adds `write`, `getpid`, and `checksum`, and hardens the existing `sum` and `print` calls. The final demo boots the upgraded kernel in QEMU and runs nine checks automatically.

## Grader quick start

Use **x86-64 Ubuntu or Debian** with a graphical desktop so you can see the QEMU window. An x86-64 Linux VM also works. Install the tools once:

```sh
sudo apt update &&
sudo apt install -y make gcc-multilib binutils nasm python3 qemu-system-x86
```

1. Extract the submitted ZIP and open a terminal in the folder containing `README.md`, `Makefile`, and `src/`. You can also [download the current repository ZIP](https://github.com/RayQCodes/OS/archive/refs/heads/master.zip) and open the extracted `OS-master` folder.
2. Paste this block from that folder:

   ```sh
   make -B CROSS= DEMO_SOURCE=blank.asm &&
   qemu-system-i386 -m 128 -drive file=bin/os.bin,format=raw
   ```

3. The demo runs as soon as PeachOS boots. Look for **nine PASS lines** in the QEMU window and close it when finished.

The build works from an extracted ZIP without Git metadata. `CROSS=` uses the system GCC to build the 32-bit kernel. `-B` rebuilds the included objects and image from source. The build and emulator run as a regular user.

If Make says it cannot find a Makefile, check your current folder with `pwd` and `ls`. If the QEMU window shows a benchmark instead, close it and rerun the exact block above to rebuild with `blank.asm`. If the original `i686-elf` cross-compiler and linker are already on your PATH, use `make -B DEMO_SOURCE=blank.asm` for the build step.

## Expected live demo output

```text
PeachOS syscall demo
PASS sum returned 42
Peach <- PASS write returned 5 and printed exactly 5 bytes
PASS getpid returned 0
PASS checksum across two pages returned 266
PASS write rejected an oversized request
PASS print rejected an unterminated string
PASS checksum rejected a null buffer
PASS dispatcher rejected an unknown syscall
PASS valid print after rejected requests. Demo complete.
```

The final demo is [`programs/blank/blank.asm`](programs/blank/blank.asm). It checks the syscall return values before printing PASS. The four rejection cases cover a request over the size limit, a string with no terminator in the allowed range, a null pointer with a nonzero length, and an unregistered syscall number. The last line shows that a valid call still succeeds afterward. The three-check [C walkthrough](programs/blank/syscall_demo.c) is also included as a reading aid.

## Implementation and design decisions

The original kernel provided `sum` and `print`. Its syscall helpers could read from the user stack directly, and the original print handler ignored the string-copy result. This upgrade checks the arguments on the stack and the bytes at any address supplied by those arguments. It validates the user-access bits at both paging levels and checks each page the requested bytes span. The kernel copies the data into its own storage before acting on it, so a failed `write` produces no partial output.

| ID in EAX | Call | Result on success |
| --- | --- | --- |
| 0 | `sum(a, b)` | 32-bit sum |
| 1 | `print(string)` | Zero after printing a NUL-terminated string |
| 2 | `write(buffer, length)` | Exact number of bytes written |
| 3 | `getpid()` | Calling process ID |
| 4 | `checksum(buffer, length)` | Sum of the unsigned byte values |

The first argument goes at the top of the user stack. The program invokes `int 0x80` and reads the result in EAX. Rejected arguments return `-2` and an unknown syscall returns `-7`. The length-based calls accept 0–1,024 bytes and skip the memory read for a zero-length request. The 1,024-byte `print` limit includes its terminator.

| Code to show in the walkthrough | Purpose |
| --- | --- |
| [`src/idt/idt.asm`](src/idt/idt.asm) and [`src/idt/idt.c`](src/idt/idt.c) | Enter through `int 0x80`, validate the syscall number, dispatch the call, and return its result. Only the syscall gate is directly callable from user mode. |
| [`src/task/task.c`](src/task/task.c) and [`src/memory/paging/paging.c`](src/memory/paging/paging.c) | Validate stack and buffer reads while the kernel page table is active. Task defaults are supervisor-only, and the process loader explicitly grants user access to program and stack pages. |
| [`src/isr80h/io.c`](src/isr80h/io.c) | Show `read_buffer_argument`: it fetches the address and length, enforces the size limit, and calls the checked copy shared by `write` and `checksum`. The checked `print` handler requires a terminator before displaying text. |
| [`src/isr80h/misc.c`](src/isr80h/misc.c) and [`src/isr80h/isr80h.c`](src/isr80h/isr80h.c) | Read both `sum` arguments in one checked copy, implement `getpid` using the current process, and register the new handlers. |
| [`src/kernel.c`](src/kernel.c) and [`scripts/make-image.py`](scripts/make-image.py) | Add byte-counted console output and bounded scrolling, and build the bootable FAT16 disk image without mounting it. |

The live demo verifies syscall behavior. Separate QEMU page-table inspection confirmed supervisor-only access for a representative kernel code page and user access for the demo program and stack pages.

## Performance evaluation

[`programs/blank/benchmark.asm`](programs/blank/benchmark.asm) warms up with 1,000 valid `sum` calls and times five batches of 10,000 calls. Each iteration verifies that the result is 42. The program prints each elapsed guest timestamp-counter count in hexadecimal after the timed batch. Convert each value to decimal, divide by 10,000, and take the median of the five per-call measurements.

| Kernel | Guest TSC ticks per call, five samples | Median |
| --- | --- | ---: |
| Original PeachOS (`4420f01`) | 62,300 · 61,526 · 59,715 · 62,964 · 60,871 | 61,526 |
| Upgraded PeachOS | 26,215 · 23,523 · 22,983 · 23,788 · 22,907 | 23,523 |

Both runs used the same benchmark, GCC 14.2, disk layout, and QEMU 10.0.13 with TCG. The measurement includes argument setup and result checks and excludes console writes. The original `sum` switches page tables for each argument. The upgraded handler reads both arguments under the active kernel page table. Results describe this emulated `sum` workload and will vary by host and QEMU settings.

To rerun the upgraded benchmark from the project folder:

```sh
make -B CROSS= DEMO_SOURCE=benchmark.asm &&
qemu-system-i386 -m 128 -drive file=bin/os.bin,format=raw
```

To compare with the original kernel, close QEMU and run the following after the benchmark build. This optional comparison needs Git and network access, including when the main project came from a ZIP.

```sh
baseline_dir=$(mktemp -d) &&
git clone https://github.com/RayQCodes/OS.git "$baseline_dir" &&
git -C "$baseline_dir" checkout --detach 4420f01 &&
cp Makefile "$baseline_dir/Makefile" &&
make -B -C "$baseline_dir" CROSS= bin/kernel.bin &&
python3 scripts/make-image.py "$baseline_dir/baseline.img" bin/boot.bin \
    "$baseline_dir/bin/kernel.bin" hello.txt programs/blank/blank.bin &&
qemu-system-i386 -m 128 -drive file="$baseline_dir/baseline.img",format=raw
```

Run the grader quick-start block again to restore the assembly demo.

## Phase 3 presentation and submission

The syscall upgrade, assembly demo, and benchmark are implemented. Remaining submission work is to rehearse the live demo, record the walkthrough, and assemble the ZIP, report, and slides.

| Time | What to show |
| --- | --- |
| 0:00–2:00 | Explain the project goal and how the original PeachOS handled syscall inputs. |
| 2:00–8:30 | Show the modified interrupt, paging, and memory-copy code. Explain why the stack arguments and the memory they point to both need to be checked. |
| 8:30–11:00 | Walk through the three new calls and the shared buffer helper. Each teammate should identify the files or functions they actually implemented and explain their contribution. |
| 11:00–14:00 | Boot QEMU live. Show the successful calls, the rejected requests, and the final successful print. |
| 14:00–15:00 | Explain the benchmark method, results, and limits. State what is complete and what submission work remains. |

Use the timeline as a 15-minute outline. The Phase 3 recording can be up to 30 minutes and should show the code changes, each team member's implementation contribution, the working demo, and the performance method. The in-class presentation requires a separate live demo.

The submission also includes the source ZIP with comments on modified and added functions, this grader README, a report on the implementation and design decisions with the performance evaluation, and PowerPoint slides.
