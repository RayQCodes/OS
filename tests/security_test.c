#include "isr80h/security.h"
#include "isr80h/isr80h.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    struct audit_record rows[AUDIT_CAPACITY];
    assert(audit_recent(0, rows, AUDIT_CAPACITY) == 0);

    // Exhaust the profile's bit positions and test out-of-range IDs.
    for (int id = -1; id <= 32; id++)
    {
        bool standard = (id >= 0 && id <= 4) || id == 6;
        assert(syscall_allowed(SYSCALL_PROFILE_STANDARD, id) == standard);
        assert(syscall_allowed(SYSCALL_PROFILE_RESTRICTED, id) ==
               (standard && id != SYSTEM_COMMAND2_WRITE));
    }
    assert(!syscall_allowed((enum syscall_profile)99, SYSTEM_COMMAND0_SUM));

    // Mix two PIDs in the same ring, including entries that will be overwritten.
    for (unsigned i = 1; i <= 80; i++)
        audit_record_call(i % 2, i, i % 2 ? AUDIT_DENIED : AUDIT_OK, i % 2 ? -9 : 0);

    for (unsigned pid = 0; pid <= 1; pid++)
    {
        assert(audit_recent(pid, rows, AUDIT_CAPACITY) == 32);
        for (unsigned i = 0; i < 32; i++)
        {
            unsigned sequence = 80 - pid - i * 2;
            assert(rows[i].sequence == sequence);
            assert(rows[i].pid == pid);
            assert(rows[i].command == (int)sequence);
            assert(rows[i].outcome == (pid ? AUDIT_DENIED : AUDIT_OK));
            assert(rows[i].status == (pid ? -9 : 0));
        }
    }

    assert(audit_recent(0, rows, 0) == 0);
    assert(audit_recent(0, rows, 1) == 1 && rows[0].sequence == 80);
    assert(audit_recent(2, rows, AUDIT_CAPACITY) == 0);
    puts("PASS allowlists, unknown profiles, bounded wrap, order, and PID filtering");
}
