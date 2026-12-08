# PeachOS Phase 3 — Secure syscall interface

This project upgrades the original 32-bit PeachOS kernel. The kernel now checks the arguments a user program passes to a syscall and keeps its own pages supervisor-only. The upgrade adds `write`, `getpid`, and `checksum`, and hardens the existing `sum` and `print` calls. The team completed the in-class presentation and live assembly demo. The instructions below let the grader reproduce the same nine-check QEMU run from the submitted source.

## Run the assembly demo locally

### 1. Install the tools

Use **64-bit Ubuntu or Debian on an x86 computer** with a graphical desktop. An x86-64 Linux virtual machine with a desktop also works. Open a terminal and run:

```sh
sudo apt update &&
sudo apt install -y make gcc-multilib binutils nasm python3 qemu-system-x86 unzip
```

Package installation requires internet access and administrator privileges. Once the tools are installed, the build and demo run locally as a regular user.

### 2. Extract the submitted source ZIP

Extract `OS-master.zip` using your file manager. To extract it from a terminal, open the folder containing the ZIP and run:

```sh
unzip OS-master.zip
cd OS-master
```

If the archive uses a different folder name, open the extracted folder that directly contains `Makefile`, `hello.txt`, and `src/`. The essential files are:

```text
OS-master/
├── Makefile
├── hello.txt
├── src/                       (complete folder)
├── scripts/
│   └── make-image.py
└── programs/
    └── blank/
        ├── Makefile
        ├── linker.ld
        └── blank.asm
```

The included `programs/blank/benchmark.asm` supports the optional performance test below.

### 3. Build and boot PeachOS

From the extracted project folder, run:

```sh
make -B CROSS= DEMO_SOURCE=blank.asm &&
qemu-system-i386 -m 128 -drive file=bin/os.bin,format=raw
```

The build regenerates `bin/os.bin` from source. QEMU opens only after a successful build. The assembly demo runs automatically at boot and ends with nine PASS lines. Close the QEMU window when finished.

If Make cannot find `Makefile`, run `pwd` and `ls` to confirm you are in the project folder. If a tool is missing, rerun the installation step. If QEMU cannot open a display, run it from a terminal inside the Linux graphical desktop.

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

The final demo is [`programs/blank/blank.asm`](programs/blank/blank.asm). It checks the syscall return values before printing PASS. The four rejection cases cover a request over the size limit, a string with no terminator in the allowed range, a null pointer with a nonzero length, and an unregistered syscall number. The last line shows that a valid call still succeeds afterward.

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

The table above records the original-kernel comparison from the project evaluation. The command above reruns the upgraded benchmark from the submitted source.

Run the commands in **Build and boot PeachOS** again to restore the assembly demo.

## Phase 3 presentation and results

The team completed the Phase 3 presentation and live QEMU demo. The assembly demo exercised the three new syscalls, verified that the existing calls still worked, and showed how the upgraded kernel responds to invalid requests. All nine checks passed, including a valid print after the rejected requests.

The implementation notes above identify the code to compare with the original PeachOS. The performance section documents the measurement method, both sets of results, and how to reproduce the comparison. The Phase 3 handout calls for a walkthrough recording of up to 30 minutes covering the code changes and each teammate’s implementation contributions, a ZIP of the commented source with this README, an implementation and performance report, and PowerPoint slides.
