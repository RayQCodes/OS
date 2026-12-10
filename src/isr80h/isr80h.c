#include "isr80h.h"
#include "idt/idt.h"
#include "misc.h"
#include "io.h"
#include "audit_view.h"

// Register the Phase 3 calls and the caller-scoped Phase 4 audit view.
void isr80h_register_commands()
{
    isr80h_register_command(
        SYSTEM_COMMAND0_SUM,
        isr80h_command0_sum
    );

    isr80h_register_command(
        SYSTEM_COMMAND1_PRINT,
        isr80h_command1_print
    );
    isr80h_register_command(SYSTEM_COMMAND2_WRITE, isr80h_command2_write);
    isr80h_register_command(SYSTEM_COMMAND3_GETPID, isr80h_command3_getpid);
    isr80h_register_command(SYSTEM_COMMAND4_CHECKSUM, isr80h_command4_checksum);
    isr80h_register_command(SYSTEM_COMMAND6_AUDIT_VIEW, isr80h_command6_audit_view);
}
