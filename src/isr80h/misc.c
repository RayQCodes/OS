#include "misc.h"
#include "kernel.h"
#include "task/process.h"

// Preserve the original 32-bit result while validating both stack arguments.
int isr80h_command0_sum(struct interrupt_frame* frame, uint32_t* value)
{
    uint32_t args[2];
    int result = task_read_stack(task_current(), args, 2);
    if (result < 0)
        return result;

    *value = args[0] + args[1];
    return 0;
}

// Read the ID from the kernel-owned current process object.
int isr80h_command3_getpid(struct interrupt_frame* frame, uint32_t* value)
{
    *value = task_current()->process->id;
    return 0;
}
