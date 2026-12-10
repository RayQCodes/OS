# Phase 4 internal contract and implementation plan

Baseline is Phase 3 commit `8f9c7a9`. Its syscall IDs 0–4, stack arguments,
EAX results, paging checks, demo, and benchmark remain compatible.

1. Verify the unchanged Phase 3 image in QEMU.
2. Separate handler status from its value, then enforce each process's profile
   in the syscall dispatcher before reading its arguments.
3. Record the outcome once per dispatch and expose a caller-scoped console view.
4. Boot the same Phase 4 demo under both profiles, verify ring wrap and
   caller-scoped retrieval, then rerun Phase 3 and compare identical workloads.

| Interface | Contract |
| --- | --- |
| Kernel process loader | Assigns an allowlist at load time. The normal loader uses the standard profile. User code has no setter. |
| Standard profile | Allows IDs 0–4 and ID 6. |
| Restricted profile | Allows IDs 0, 1, 3, 4, and 6. Denies ID 2 before inspecting arguments or printing. |
| Dispatcher | Unknown commands return `-7`; registered commands denied by policy return `-9`; argument errors retain their Phase 3 status. ID 5 remains unregistered. |
| Internal handler | Returns 0 and optionally sets a 32-bit result on success, or returns a negative error status. This preserves all possible `sum` bit patterns. |
| Audit append | Adds one PID, signed syscall ID, outcome, and status per dispatch to a 64-entry kernel ring. Overwrites the oldest record when full. |
| Audit lookup | Returns up to the requested number of newest records for exactly one supplied PID, newest first. It is kernel-only. |
| Syscall 6 | Displays up to eight previous caller-owned records on the console, oldest first. Takes no arguments; returns number displayed. Its own dispatch is logged after the view completes. |

Outcomes are OK, INVALID, DENIED, and UNKNOWN. INVALID represents a handler
error. The kernel never stores user pointers or payloads in audit entries.
The single-core syscall interrupt gate serializes ring access. Records are
volatile and reset on reboot. Process slots are not reused in this kernel.
The restricted demo build uses the same user program with a different
kernel-assigned profile and process slot, requiring no changes to scheduling.
