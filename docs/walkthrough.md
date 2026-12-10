# Phase 4 recorded walkthrough script

**Raymond Quan and Pragalv Bhattarai · approximately 15 minutes**

Record the live terminal and QEMU windows. Preinstall the tools and extract the source ZIP. Open the linked files before recording. At the contribution segment, each presenter states the actual functions they personally implemented, reviewed, or tested. The allocation below is speaking order and can be swapped.

## 0:00–1:30 · Raymond · Project purpose

“Phase 3 checked syscall inputs and protected kernel memory. Phase 4 adds two questions. Is this process allowed to make the call? What happened when it tried? We answer the first with a kernel-assigned profile and the second with a kernel-owned audit log.”

Name both team members and briefly state each person's actual implementation contribution. Put the two questions and the baseline commit on screen.

## 1:30–4:00 · Pragalv · Profiles and dispatcher

Open `src/task/process.c`, `src/isr80h/security.c`, and `src/idt/idt.c`.

“Each process has a profile set by the kernel loader. Standard allows the Phase 3 calls. Restricted removes write. When a request arrives, the dispatcher checks the command exists, then checks the process profile. A denied call returns minus nine before the write handler can read or print anything.”

Point to the separate handler status and value. “The result of a successful sum can have the same bits as minus two. The separate status lets the audit classify it correctly without changing what user programs receive.”

## 4:00–6:30 · Raymond · Audit storage and visibility

Open `security.c` and `audit_view.c`.

“For every attempt, the kernel saves the process ID, syscall ID, outcome, and status. The ring holds 64 records and reuses the oldest slot when full. The viewer copies up to eight recent records for the caller's own PID and prints them oldest to newest. Audit records stay in memory. Only the viewer prints them.”

Show OK, INVALID, DENIED, and UNKNOWN. Point out that the viewer's own event is recorded after it returns and appears in a later view.

## 6:30–10:30 · Both · Live demo

From the extracted Phase 4 source folder:

```sh
make -B CROSS= DEMO_SOURCE=phase4.asm RESTRICTED=0 &&
qemu-system-i386 -m 128 -drive file=bin/os.bin,format=raw
```

“PID 0 prints exactly five bytes and the audit confirms call 2 succeeded. An allowed checksum with a null buffer returns minus two. The unknown syscall returns minus seven. The signed-looking sum appears as OK.”

Close QEMU and rerun:

```sh
make -B CROSS= DEMO_SOURCE=phase4.asm RESTRICTED=1 &&
qemu-system-i386 -m 128 -drive file=bin/os.bin,format=raw
```

“The kernel now loads the same program as PID 1 with the restricted profile. The same write is denied and the payload is absent. Even the write with bad arguments is denied before validation. Checksum still has permission, so its invalid buffer is reported as INVALID.”

These are two fresh boots with different kernel-selected profiles. Close QEMU before starting the next command.

## 10:30–12:30 · Pragalv · Tests and regression

```sh
python3 tests/verify.py
```

“The host test checks both allowlists, mixes two PIDs in one audit ring, verifies PID filtering, and checks exactly which events survive wraparound. The QEMU tests boot the original nine-check demo on Phase 4 and validate the page flags and the complete audit output from both profile boots.”

## 12:30–14:00 · Raymond · Performance

```sh
python3 tests/verify.py --baseline ../Phase3-baseline
```

“We used the same sum benchmark in both kernels. Each boot warmed up with 1,000 calls, then timed five batches of 10,000. We alternated the order across three pairs. The medians were 20,675 and 21,033 guest TSC ticks per call, an observed increase of 1.73%. The measurements overlap, were taken under emulation, and do not isolate the cost of each feature or measure the viewer. Audit storage is in memory, so console output is outside the timed workload.”

Use the recorded results on the slide when numbers from a fresh run differ.

## 14:00–15:00 · Both · Conclusion and questions

“Phase 4 preserves the original demo and adds a policy decision plus an audit trail. We verified what the program could observe and inspected the kernel page permissions separately. The ring is bounded and volatile, and the demo uses separate boots. The project is reproducible from the submitted source ZIP.”

- **Why check permission first?** The denied handler never reads the arguments or produces its side effects.
- **Why keep lookup before policy?** Unregistered IDs retain the original unknown-command result.
- **Why allow console audit output for the restricted profile?** It shows kernel-generated metadata only for the caller. It gives the caller no general buffer-writing permission.
- **Why is a negative-looking sum still OK?** Internal status and user-visible result are separate 32-bit values.
- **What happens at capacity?** The next append overwrites the oldest entry. The host test checks all 64 surviving sequences and the PID split.
- **What would need redesign for multiple cores or slot reuse?** Synchronize ring access and identify process lifetime separately from a reusable PID.
