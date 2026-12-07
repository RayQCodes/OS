/* Freestanding PeachOS user program. The loader starts executing the first
 * instruction in the binary, so keep _start first and compile with -O0. */

enum {
    SYS_WRITE = 2,
    SYS_GETPID = 3,
    SYS_CHECKSUM = 4
};

static int buffer_call(int number, const char *buffer, unsigned length);
static int getpid(void);

#define SHOW(text) ((void)buffer_call(SYS_WRITE, (text), sizeof(text) - 1))

void _start(void)
{
    SHOW("PeachOS C syscall demo\n");

    // Write the first five bytes of "PeachOS" and expect a return value of 5.
    int written = buffer_call(SYS_WRITE, "PeachOS", 5);
    if (written == 5)
        SHOW(" - PASS write returned 5\n");
    else
        SHOW(" - FAIL write expected 5\n");

    // Sum the four ASCII bytes in "ABCD" and expect 266.
    int checksum = buffer_call(SYS_CHECKSUM, "ABCD", 4);
    if (checksum == 266)
        SHOW("PASS checksum returned 266\n");
    else
        SHOW("FAIL checksum expected 266\n");

    // Read the process ID. This boot demo runs as the first process, ID 0.
    int pid = getpid();
    if (pid == 0)
        SHOW("PASS getpid returned 0\n");
    else
        SHOW("FAIL getpid expected 0\n");

    SHOW("Demo complete\n");
    for (;;)
        __asm__ volatile ("pause");
}

static int buffer_call(int number, const char *buffer, unsigned length)
{
    // PeachOS expects the buffer at the top of the user stack.
    __asm__ volatile (
        "pushl %[length]\n\t"
        "pushl %[buffer]\n\t"
        "int $0x80\n\t"
        "addl $8, %%esp"
        : "+a" (number)
        : [buffer] "r" (buffer), [length] "r" (length)
        : "cc", "memory"
    );
    return number;
}

static int getpid(void)
{
    int result = SYS_GETPID;
    __asm__ volatile ("int $0x80" : "+a" (result) : : "cc", "memory");
    return result;
}
