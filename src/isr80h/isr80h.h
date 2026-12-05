#ifndef ISR80H_H
#define ISR80H_H

enum SystemCommands
{
    SYSTEM_COMMAND0_SUM,
    SYSTEM_COMMAND1_PRINT,
    SYSTEM_COMMAND2_WRITE,
    SYSTEM_COMMAND3_GETPID,
    SYSTEM_COMMAND4_CHECKSUM,
};

void isr80h_register_commands();

#endif
