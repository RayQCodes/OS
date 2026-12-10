#ifndef ISR80H_IO_H
#define ISR80H_IO_H

#include <stdint.h>

struct interrupt_frame;

int isr80h_command1_print(struct interrupt_frame* frame, uint32_t* value);

int isr80h_command2_write(struct interrupt_frame* frame, uint32_t* value);
int isr80h_command4_checksum(struct interrupt_frame* frame, uint32_t* value);

#endif
