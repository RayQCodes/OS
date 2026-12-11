# PeachOS Phase 4 — Syscall auditing and access control

This final-exam project extends Phase 3 with a kernel-owned audit log and per-process syscall permissions. It preserves the original syscall interface and nine-check regression demo.

## Install the tools

Use **x86-64 Ubuntu or Debian with a graphical desktop**. A Linux VM with a desktop works. In a terminal, install the tools once.

```sh
sudo apt update &&
sudo apt install -y make gcc-multilib binutils nasm python3 qemu-system-x86 unzip
```

Extract `PeachOS-Phase4-source.zip` and open a terminal in the `PeachOS-Phase4` folder that contains `Makefile`, `src/`, and `programs/`. The archive also contains a sibling `Phase3-baseline` folder for the timing comparison. Building and running the extracted project uses local files and does not need administrator privileges.

After the tools are installed, the demos and tests run from the source ZIP. The files needed for both demos are the top-level `Makefile`, `hello.txt`, the complete `src/` tree, `scripts/make-image.py`, and `programs/blank/` with its `Makefile`, linker script, and demo sources. Keep `tests/` for automated verification and the sibling baseline folder for the performance comparison.

## Reproduce the live assembly demo

### 1. Standard profile

```sh
make -B CROSS= DEMO_SOURCE=phase4.asm RESTRICTED=0 &&
qemu-system-i386 -m 128 -drive file=bin/os.bin,format=raw
```

The program runs automatically at boot. PID 0 prints `Peach`, and its audit view includes `call=2 OK status=0`, `call=4 INVALID status=-2`, and `call=-1 UNKNOWN status=-7`. Look for `PASS Phase 4 demo complete.` Close QEMU to continue.

### 2. Restricted profile

```sh
make -B CROSS= DEMO_SOURCE=phase4.asm RESTRICTED=1 &&
qemu-system-i386 -m 128 -drive file=bin/os.bin,format=raw
```

The same assembly source runs as PID 1, whose kernel-assigned profile denies `write`. The screen shows `PASS restricted write denied (-9)` without the five-byte `Peach` output. The audit view shows two `call=2 DENIED status=-9` records, including a denied request with a null buffer. The allowed checksum still succeeds, and its invalid argument is reported separately. The demo ends with `PASS Phase 4 demo complete.`

These are independent boots. The kernel assigns the profile when loading the process, and a caller cannot change it. The standard profile permits the five Phase 3 calls. The restricted profile removes `write`. Both can view their own recent audit records through syscall 6. Syscall 5 remains unregistered.

## Run the C tests in QEMU

From the extracted Phase 4 folder, confirm `programs/blank/phase4_test.c` is present. These commands build a separate `phase4-c.img` for the C test. The test starts automatically at boot.

### 1. Standard profile

```sh
gcc -m32 -O0 -ffreestanding -fno-pie -fno-stack-protector \
    -c programs/blank/phase4_test.c -o phase4_test.o &&
ld -m elf_i386 -T programs/blank/linker.ld -o blank.bin phase4_test.o &&
make -B CROSS= RESTRICTED=0 bin/boot.bin bin/kernel.bin &&
python3 scripts/make-image.py phase4-c.img bin/boot.bin bin/kernel.bin hello.txt blank.bin &&
qemu-system-i386 -m 128 -drive file=phase4-c.img,format=raw
```

PID 0 prints `Demo`. Look for `PASS standard write returned 5` and audit row `#3 pid=0 call=2 OK status=0`. The null write is `INVALID status=-2`. Close QEMU before the next run.

### 2. Restricted profile

Use the same compiled `blank.bin` from Step 1.

```sh
make -B CROSS= RESTRICTED=1 bin/boot.bin bin/kernel.bin &&
python3 scripts/make-image.py phase4-c.img bin/boot.bin bin/kernel.bin hello.txt blank.bin &&
qemu-system-i386 -m 128 -drive file=phase4-c.img,format=raw
```

PID 1 shows `PASS restricted write denied` and audit row `#3 pid=1 call=2 DENIED status=-9`. The `Demo` payload is absent. The null write is also denied because the kernel checks permission before reading the buffer.

Both runs show a checksum of `266`, rejection of a null checksum and an unknown syscall, a successful `sum` whose result bits equal `-2`, and eight caller-owned audit records. Both runs end with `PASS Phase 4 C tests complete`. Any `FAIL` line means an actual result differed from the expected result. The headless runner in the next section verifies the assembly demo and the kernel unit test independently.

## Automated checks and Phase 3 regression

Run from the Phase 4 source folder.

```sh
python3 tests/verify.py
```

This compiles a host test for both allowlists, unknown profile handling, per-PID filtering, log ordering, and 64-entry wraparound. It builds separate images, boots three QEMU guests without a display, and checks the VGA output and selected page permissions. The QEMU checks cover the nine Phase 3 cases and both Phase 4 profiles, including successful, invalid, denied, and unknown audit outcomes. A valid `sum` whose return bits equal `-2` is checked as `OK`. Test runs use temporary build directories.

To view the original nine-check demo on the Phase 4 kernel:

```sh
make -B CROSS= DEMO_SOURCE=blank.asm RESTRICTED=0 &&
qemu-system-i386 -m 128 -drive file=bin/os.bin,format=raw
```

## Performance evaluation

From `PeachOS-Phase4`, run the same benchmark against both source folders.

```sh
python3 tests/verify.py --baseline ../Phase3-baseline
```

The runner alternates the order across three pairs of QEMU boots. Each boot warms up with 1,000 `sum` calls and times five batches of 10,000 calls. Timed batches include argument setup and result validation. Console writes occur outside timing, and audit entries are recorded in memory. Fifteen measurements per kernel are summarized by their median.

| Kernel | Median guest TSC ticks per call |
| --- | ---: |
| Phase 3, commit `8f9c7a9` | 20,675.3538 |
| Phase 4, standard profile | 21,033.0610 |

The observed median change was **+1.73%** with QEMU 10.0.13 TCG and GCC 14.2. The runs overlap substantially, and the measurement covers one emulated success workload. It does not establish a hardware cost or measure the audit display operation. See [the raw measurements](docs/performance.txt) and [the functional test output](docs/verification.txt).

## Code map

| File | What it does |
| --- | --- |
| [`src/idt/idt.c`](src/idt/idt.c) | Looks up the syscall, checks permissions, invokes the handler when allowed, and records one outcome. |
| [`src/isr80h/security.c`](src/isr80h/security.c) | Defines the kernel allowlists and the 64-entry ring. Filters records by PID. |
| [`src/isr80h/audit_view.c`](src/isr80h/audit_view.c) | Displays at most eight caller-owned records, oldest first. |
| [`src/task/process.c`](src/task/process.c) and [`src/kernel.c`](src/kernel.c) | Assign and select the boot process profile before entering user mode. |
| [`src/isr80h/io.c`](src/isr80h/io.c) and [`src/isr80h/misc.c`](src/isr80h/misc.c) | Preserve Phase 3 results while returning an independent internal error status. |
| [`programs/blank/phase4.asm`](programs/blank/phase4.asm) | Runs the same syscall cases under both boot profiles and checks their outcomes. |
| [`programs/blank/phase4_test.c`](programs/blank/phase4_test.c) | Runs commented pass and rejection cases through the syscall interface and displays the eight audit records. |

[Internal API contract](docs/contract.md)

If Make cannot find `Makefile`, use `pwd` and `ls` to check your folder. If QEMU cannot open a display, run it from a terminal inside the graphical Linux desktop or use the headless automated runner above.
