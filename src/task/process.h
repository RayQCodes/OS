#ifndef PROCESS_H
#define PROCESS_H

#include <stdint.h>
#include "task.h"
#include "config.h"
#include "kernel.h"
#include "isr80h/security.h"
struct process
{
    // Process ID
    uint16_t id;

    // Assigned by the kernel before the process enters user mode.
    enum syscall_profile syscall_profile;

    // Executable filename
    char filename[PEACHOS_MAX_PATH];

    // Main task owned by this process
    struct task* task;

    // Memory allocations owned by the process
    void* allocations[PEACHOS_MAX_PROGRAM_ALLOCATIONS];

    // Physical pointer to loaded program data
    void* ptr;

    // Physical pointer to user stack memory
    void* stack;

    // Size of loaded program data
    uint32_t size;


   struct keyboard_buffer
{
    char buffer[PEACHOS_KEYBOARD_BUFFER_SIZE];
    int tail;
    int head;
} keyboard;
};

struct process* process_current();
struct process* process_get(int process_id);

int process_load_for_slot(const char* filename, struct process** process,
                          int process_slot, enum syscall_profile profile);
int process_load(const char* filename, struct process** process);

#endif
