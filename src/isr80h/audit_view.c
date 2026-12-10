#include "audit_view.h"
#include "security.h"
#include "task/process.h"
#include "kernel.h"

// Convert a 32-bit number without libc or dynamic allocation.
static void print_unsigned(uint32_t number)
{
    char text[10];
    unsigned start = sizeof(text);
    do
    {
        text[--start] = '0' + number % 10;
        number /= 10;
    } while (number);
    terminal_write(text + start, sizeof(text) - start);
}

// The unsigned subtraction also handles the largest negative integer.
static void print_signed(int number)
{
    if (number < 0)
        print("-");
    print_unsigned(number < 0 ? 0u - (uint32_t)number : (uint32_t)number);
}

// Display only the current process's records, with no user pointers or PID input.
int isr80h_command6_audit_view(struct interrupt_frame* frame, uint32_t* value)
{
    static const char* const names[] = {"OK", "INVALID", "DENIED", "UNKNOWN"};
    struct audit_record records[AUDIT_DISPLAY_LIMIT];
    uint16_t pid = task_current()->process->id;
    size_t count = audit_recent(pid, records, AUDIT_DISPLAY_LIMIT);

    print("Audit: recent syscalls for PID ");
    print_unsigned(pid);
    print("\n");

    for (size_t i = count; i > 0; i--)
    {
        const struct audit_record* item = &records[i - 1];
        print("#");
        print_unsigned(item->sequence);
        print(" pid=");
        print_unsigned(item->pid);
        print(" call=");
        print_signed(item->command);
        print(" ");
        print(names[item->outcome]);
        print(" status=");
        print_signed(item->status);
        print("\n");
    }

    *value = count;
    return 0;
}
