#ifndef ISR80H_MISC_H
#define ISR80H_MISC_H

#include <stdint.h>

struct interrupt_frame;

int isr80h_command0_sum(struct interrupt_frame* frame, uint32_t* value);

int isr80h_command3_getpid(struct interrupt_frame* frame, uint32_t* value);

#endif
