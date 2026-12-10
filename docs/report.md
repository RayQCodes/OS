# PeachOS Phase 4
## Implementation and evaluation report

Raymond Quan and Pragalv Bhattarai | Final exam alternative

## 1. Motivation and baseline

Phase 3 introduced checked user-stack and buffer reads, supervisor-only kernel mappings, and three new syscalls on the existing 32-bit int 0x80 interface. Those controls address malformed input and access to user memory. Phase 4 adds a policy decision for otherwise valid commands and records each attempted syscall. The reference baseline is commit 8f9c7a9072f112d9c41baed2b576e43e56805124. Its existing nine-check user program passed in QEMU before the extension, and representative page flags were verified.

## 2. Design and implementation

Kernel process objects carry a profile assigned when the process is loaded. The standard profile allows syscall IDs 0–4 and 6. The restricted profile denies write (ID 2) while allowing sum, print, getpid, checksum, and the caller-scoped audit view. The narrow restriction is easy to observe and keeps existing input checks demonstrable. No user interface modifies the assigned profile.

The dispatcher first looks up the requested command. An unregistered or out-of-range ID returns -7. A registered but denied command returns -9 before reaching the handler. For an allowed request, the handler uses the original validation and returns a separate status and result. Existing callers still receive the result or error through EAX. In particular, sum can return every 32-bit bit pattern. Audit classification does not mistake a successful result whose bits equal -2 for an argument error.

A 64-record ring holds sequence, PID, signed syscall ID, outcome, and kernel status. An append uses a fixed index and overwrites the oldest record at capacity. It performs no allocation or terminal I/O. Outcomes are OK, INVALID for handler errors, DENIED for policy rejections, and UNKNOWN for unregistered IDs. A single-core interrupt gate serializes appends and reads in this kernel.

Syscall 6 prints the last eight retained records belonging to the caller, oldest first. The viewer takes no PID or output buffer from user space. Its own entry is appended after the view completes. The ring logs metadata and never stores user addresses or buffer contents. The view intentionally uses console output to make audit results observable in QEMU.

## 3. Function-by-function reference

- process_load_for_slot assigns the kernel-selected profile and validates the slot index. process_load supplies the standard profile for ordinary loads.
- kernel_main selects the standard boot or the restricted demo boot. The standard boot runs as PID 0. The restricted boot loads the same binary as PID 1. Each boot uses the existing task entry path.
- syscall_allowed checks a command against the active profile's mask. It rejects unknown profiles and out-of-range bit shifts.
- isr80h_handle_command validates the command, checks policy, calls permitted handlers, and records exactly one outcome before returning.
- isr80h_register_commands adds the audit view at ID 6 and leaves ID 5 unused. The internal ISR80H_COMMAND type now returns a status and takes an output value pointer.
- audit_record_call inserts a record, advances the ring position, and caps the retained count at 64. audit_recent copies matching entries newest first up to the requested limit.
- isr80h_command6_audit_view obtains the caller PID, prints up to eight records in chronological order, and returns the number shown. print_unsigned converts an unsigned number for the console. print_signed handles signed command IDs and errors without signed overflow.
- isr80h_command0_sum retains the checked stack read and writes the arithmetic result separately. isr80h_command3_getpid returns the current process ID through that same internal result convention.
- isr80h_command1_print retains its checked NUL-terminated copy. isr80h_command2_write retains the complete-copy-before-output rule and sets the byte count. isr80h_command4_checksum retains the unsigned byte sum. The shared read_buffer_argument and task memory validators remain in use.

## 4. Functional and security evaluation

The host unit test checked both allowlists across command values -1 to 32, fail-closed behavior for an invalid profile, and an empty audit ring. It then inserted 80 mixed-PID events and checked the exact 64 survivors, order, status, and PID filtering. It also checked zero-length and single-entry reads and an absent PID.

The QEMU automated runner built three images. It verified all nine Phase 3 regression results on Phase 4 and checked supervisor-only access for a representative kernel code page and user access for the demonstration program and stack. It checked eight exact audit lines and visible output in each Phase 4 profile boot. Standard write printed Peach and returned 5. Restricted write returned -9 without printing its payload, including a request containing a null buffer. Both profiles retained checksum argument checks. Unknown ID -1 returned -7. A sum result with the bits of -2 was recorded as OK, while the invalid checksum was recorded as INVALID. Actual functional output is bundled under docs/verification.txt.

## 5. Performance evaluation

The original Phase 3 benchmark program ran unchanged on each kernel using x86-64 Linux, GCC 14.2.0, and QEMU 10.0.13 with TCG and 128 MiB of guest memory. There were three pairs of independent boots, alternating the order by pair. Each boot warmed up with 1,000 valid sum calls and measured five batches of 10,000 calls using guest TSC ticks. Each iteration checked its result. The console displayed elapsed counts outside timed batches. Medians summarize 15 batches per kernel.

- Phase 3 median was 20,675.3538 ticks per call, with samples ranging from 19,209.9566 to 27,843.5972.
- Phase 4 median was 21,033.0610 ticks per call, with samples ranging from 20,145.7250 to 23,421.4384.
- The observed difference was 357.7072 ticks per call, or +1.73% relative to Phase 3. Raw samples are bundled under docs/performance.txt.

The ranges overlap. Guest timing depends on host scheduling and emulation. This comparison describes one successful sum workload and does not establish a hardware latency or an isolated cost for policy, logging, or audit display. Keeping console I/O outside the timed batch makes the two workloads comparable.

## 6. Scope and reproducibility

The system is single-core, records are volatile, and old entries are overwritten. The profile contrast uses two boots rather than concurrent scheduling. Same-ring PID separation is checked directly by the host test. Kernel PID slots are not reused in the current loader. A future design with PID reuse would need a lifetime identifier, and a multicore implementation would need synchronization.

The source archive includes Phase 4 and the Phase 3 build inputs so the grader can build, run tests, and reproduce the performance comparison locally. The PowerPoint and walkthrough script refer to the two live boot commands. Individual implementation attribution should be stated by each teammate based on their actual work.
