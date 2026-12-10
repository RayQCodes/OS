#include "io/io.h"
#include "idt.h"
#include "config.h"
#include "kernel.h"
#include "status.h"
#include "memory/memory.h"
#include "task/process.h"
struct idt_desc idt_descriptors[PEACHOS_TOTAL_INTERRUPTS];
struct idtr_desc idtr_descriptor;

static ISR80H_COMMAND
isr80h_commands[PEACHOS_MAX_ISR80H_COMMANDS];


extern void idt_load(struct idtr_desc* ptr);
extern void int21h();
extern void no_interrupt();
extern void isr80h_wrapper();


void idt_zero()
{
    print("Divide by zero error\n");
}

// Make only the syscall gate callable by user code.
void idt_set(int interrupt_no, void* address)
{
    struct idt_desc* desc = &idt_descriptors[interrupt_no];

    desc->offset_1 = (uint32_t)address & 0x0000FFFF;
    desc->selector = KERNEL_CODE_SELECTOR;
    desc->zero = 0x00;
    desc->type_attr = interrupt_no == 0x80 ? 0xEE : 0x8E;
    desc->offset_2 = (uint32_t)address >> 16;
}

void int21h_handler()
{
    print("Keyboard pressed!\n");

    // Tell the PIC we finished handling the interrupt
    outb(0x20, 0x20);
}

void no_interrupt_handler()
{
    // Acknowledge the PIC
    outb(0x20, 0x20);
}

void idt_init()
{
    memset(idt_descriptors, 0, sizeof(idt_descriptors));

    idtr_descriptor.limit = sizeof(idt_descriptors) - 1;
    idtr_descriptor.base = (uint32_t) idt_descriptors;

    // Point all interrupts at the generic handler first
    for (int i = 0; i < PEACHOS_TOTAL_INTERRUPTS; i++)
    {
        idt_set(i, no_interrupt);
    }

    // Divide-by-zero exception
    idt_set(0, idt_zero);

    // Keyboard IRQ1 -> interrupt 0x21
    idt_set(0x21, int21h);
    idt_set(0x80,isr80h_wrapper);
    idt_load(&idtr_descriptor);
}

// Validate the command and policy before invoking a handler. Every path is logged.
static void* isr80h_handle_command(int command, struct interrupt_frame* frame)
{
    struct process* process = task_current()->process;
    enum audit_outcome outcome;
    uint32_t value = 0;
    int status;

    if (command < 0 || command >= PEACHOS_MAX_ISR80H_COMMANDS ||
        !isr80h_commands[command])
    {
        status = -EUNIMP;
        outcome = AUDIT_UNKNOWN;
    }
    else if (!syscall_allowed(process->syscall_profile, command))
    {
        status = -EACCESS;
        outcome = AUDIT_DENIED;
    }
    else
    {
        status = isr80h_commands[command](frame, &value);
        outcome = status == 0 ? AUDIT_OK : AUDIT_INVALID;
    }

    audit_record_call(process->id, command, outcome, status);
    return status == 0 ? (void*)value : ERROR(status);
}

void* isr80h_handler(
    int command,
    struct interrupt_frame* frame
)
{
    void* res = 0;

    kernel_page();

    task_current_save_state(frame);

    res = isr80h_handle_command(
        command,
        frame
    );

    task_page();

    return res;
}

void isr80h_register_command(
    int command_id,
    ISR80H_COMMAND command
)
{
    if (
        command_id < 0 ||
        command_id >= PEACHOS_MAX_ISR80H_COMMANDS
    )
    {
        panic("The command is out of bounds\n");
    }

    if (isr80h_commands[command_id])
    {
        panic(
            "Your attempting to overwrite an existing command\n"
        );
    }

    isr80h_commands[command_id] = command;
}
