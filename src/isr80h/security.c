#include "security.h"
#include "isr80h.h"

#define SYSCALL_BIT(id) (UINT32_C(1) << (id))
#define STANDARD_MASK (SYSCALL_BIT(SYSTEM_COMMAND0_SUM) | \
    SYSCALL_BIT(SYSTEM_COMMAND1_PRINT) | SYSCALL_BIT(SYSTEM_COMMAND2_WRITE) | \
    SYSCALL_BIT(SYSTEM_COMMAND3_GETPID) | SYSCALL_BIT(SYSTEM_COMMAND4_CHECKSUM) | \
    SYSCALL_BIT(SYSTEM_COMMAND6_AUDIT_VIEW))
#define RESTRICTED_MASK (STANDARD_MASK & ~SYSCALL_BIT(SYSTEM_COMMAND2_WRITE))

static struct audit_record audit_ring[AUDIT_CAPACITY];
static size_t next_record;
static size_t record_count;
static uint32_t sequence;

// Kernel-owned allowlists fail closed on unknown profiles or command bits.
bool syscall_allowed(enum syscall_profile profile, int command)
{
    uint32_t mask;
    switch (profile)
    {
        case SYSCALL_PROFILE_STANDARD: mask = STANDARD_MASK; break;
        case SYSCALL_PROFILE_RESTRICTED: mask = RESTRICTED_MASK; break;
        default: return false;
    }
    return command >= 0 && command < 32 && (mask & SYSCALL_BIT(command));
}

// The single-core syscall interrupt gate serializes both ring operations.
void audit_record_call(uint16_t pid, int command, enum audit_outcome outcome, int status)
{
    audit_ring[next_record] = (struct audit_record){
        ++sequence, pid, command, outcome, status
    };
    next_record = (next_record + 1) % AUDIT_CAPACITY;
    if (record_count < AUDIT_CAPACITY)
        record_count++;
}

// Copy only the named PID's recent entries, newest first, into kernel memory.
size_t audit_recent(uint16_t pid, struct audit_record* records, size_t limit)
{
    size_t copied = 0;
    for (size_t offset = 0; offset < record_count && copied < limit; offset++)
    {
        size_t index = (next_record + AUDIT_CAPACITY - 1 - offset) % AUDIT_CAPACITY;
        if (audit_ring[index].pid == pid)
            records[copied++] = audit_ring[index];
    }
    return copied;
}
