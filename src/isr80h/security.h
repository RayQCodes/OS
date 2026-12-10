#ifndef SYSCALL_SECURITY_H
#define SYSCALL_SECURITY_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum syscall_profile
{
    SYSCALL_PROFILE_STANDARD,
    SYSCALL_PROFILE_RESTRICTED
};

enum audit_outcome
{
    AUDIT_OK,
    AUDIT_INVALID,
    AUDIT_DENIED,
    AUDIT_UNKNOWN
};

#define AUDIT_CAPACITY 64
#define AUDIT_DISPLAY_LIMIT 8

struct audit_record
{
    uint32_t sequence;
    uint16_t pid;
    int command;
    enum audit_outcome outcome;
    int status;
};

bool syscall_allowed(enum syscall_profile profile, int command);
void audit_record_call(uint16_t pid, int command, enum audit_outcome outcome, int status);
size_t audit_recent(uint16_t pid, struct audit_record* records, size_t limit);

#endif
