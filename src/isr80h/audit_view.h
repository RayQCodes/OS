#ifndef SYSCALL_AUDIT_VIEW_H
#define SYSCALL_AUDIT_VIEW_H

#include <stdint.h>

struct interrupt_frame;
int isr80h_command6_audit_view(struct interrupt_frame* frame, uint32_t* value);

#endif
