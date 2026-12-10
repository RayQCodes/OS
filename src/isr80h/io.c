#include "io.h"
#include "task/task.h"
#include "kernel.h"
#include "status.h"

#define SYSCALL_BUFFER_LIMIT 1024

// Print only after the complete NUL-terminated string has been validated.
int isr80h_command1_print(struct interrupt_frame* frame, uint32_t* value)
{
    struct task* task = task_current();
    uint32_t address;
    char buffer[SYSCALL_BUFFER_LIMIT];
    int result = task_read_stack(task, &address, 1);
    if (result < 0)
        return result;

    result = task_copy_from_user(task, address, buffer, sizeof(buffer), true);
    if (result < 0)
        return result;

    print(buffer);
    return 0;
}

// Both length-based calls use the same cap and checked copy.
static int read_buffer_argument(char* buffer)
{
    struct task* task = task_current();
    uint32_t args[2];
    int result = task_read_stack(task, args, 2);
    if (result < 0)
        return result;
    if (args[1] > SYSCALL_BUFFER_LIMIT)
        return -EINVARG;

    result = task_copy_from_user(task, args[0], buffer, args[1], false);
    if (result < 0)
        return result;
    return args[1];
}

// Commit the console output only after validating and copying every byte.
int isr80h_command2_write(struct interrupt_frame* frame, uint32_t* value)
{
    char buffer[SYSCALL_BUFFER_LIMIT];
    int length = read_buffer_argument(buffer);
    if (length < 0)
        return length;

    terminal_write(buffer, length);
    *value = length;
    return 0;
}

// Return an unsigned byte sum for the entire validated buffer.
int isr80h_command4_checksum(struct interrupt_frame* frame, uint32_t* value)
{
    char buffer[SYSCALL_BUFFER_LIMIT];
    int length = read_buffer_argument(buffer);
    if (length < 0)
        return length;

    uint32_t sum = 0;
    for (int i = 0; i < length; i++)
        sum += (unsigned char)buffer[i];
    *value = sum;
    return 0;
}
