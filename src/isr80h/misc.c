#include "misc.h"
#include "kernel.h"
#include "task/process.h"

// Preserve the original 32-bit result while validating both stack arguments.
void* isr80h_command0_sum(struct interrupt_frame* frame)
{
    uint32_t args[2];
    int result = task_read_stack(task_current(), args, 2);
    if (result < 0)
        return ERROR(result);

    return (void*)(args[0] + args[1]);
}

// Read the ID from the kernel-owned current process object.
void* isr80h_command3_getpid(struct interrupt_frame* frame)
{
    return (void*)(uint32_t)task_current()->process->id;
}
