/* Build as a 32-bit freestanding program with -O0. Keep _start first. */

enum {
    SYS_SUM = 0,
    SYS_PRINT = 1,
    SYS_WRITE = 2,
    SYS_GETPID = 3,
    SYS_CHECKSUM = 4,
    SYS_AUDIT_VIEW = 6,
    ERR_INVALID = -2,
    ERR_UNKNOWN = -7,
    ERR_DENIED = -9
};

static int call0(int number);
static int call2(int number, unsigned first, unsigned second);
static void print(const char *text);
static int check(int passed, const char *pass, const char *fail);

void _start(void)
{
    const char *sample = "Demo\n";
    print("Phase 4 C syscall tests\n");

    // Identify the profile fixture: standard boots as PID 0, restricted as PID 1.
    int pid = call0(SYS_GETPID);
    int restricted = pid == 1;

    // Standard prints five bytes. Restricted rejects the same request.
    int written = call2(SYS_WRITE, (unsigned)sample, 5);

    // A null write is invalid for standard and denied before validation for restricted.
    int null_write = call2(SYS_WRITE, 0, 1);

    // Both profiles may checksum ABCD. Its byte sum is 266.
    int checksum = call2(SYS_CHECKSUM, (unsigned)"ABCD", 4);

    // An allowed syscall still rejects a null buffer with a nonzero length.
    int null_checksum = call2(SYS_CHECKSUM, 0, 1);

    // An unregistered syscall returns the unknown-command error.
    int unknown = call0(5);

    // A valid sum can return -2. Its audit row should still say OK.
    int sum = call2(SYS_SUM, (unsigned)-2, 0);

    // Show the caller's eight prior records before the result messages add more.
    // Check the return count here. Inspect the displayed rows for exact outcomes.
    int records = call0(SYS_AUDIT_VIEW);

    int failures = 0;
    failures += check((pid == 0 || restricted) && written == (restricted ? ERR_DENIED : 5),
        restricted ? "PASS restricted write denied\n" : "PASS standard write returned 5\n",
        "FAIL write policy\n");
    failures += check(null_write == (restricted ? ERR_DENIED : ERR_INVALID),
        "PASS null write result\n", "FAIL null write result\n");
    failures += check(checksum == 266, "PASS checksum returned 266\n", "FAIL checksum\n");
    failures += check(null_checksum == ERR_INVALID,
        "PASS null checksum rejected\n", "FAIL null checksum\n");
    failures += check(unknown == ERR_UNKNOWN, "PASS unknown call rejected\n", "FAIL unknown call\n");
    failures += check(sum == -2, "PASS signed-looking sum result\n", "FAIL sum\n");
    failures += check(records == 8, "PASS audit returned 8 records\n", "FAIL audit count\n");
    print(failures ? "FAIL Phase 4 C tests complete\n" : "PASS Phase 4 C tests complete\n");

    for (;;)
        __asm__ volatile ("pause");
}

// PeachOS passes the syscall number in EAX and returns the result in EAX.
static int call0(int number)
{
    __asm__ volatile ("int $0x80" : "+a" (number) : : "cc", "memory");
    return number;
}

// Push the second argument first so the first is on top of the user stack.
static int call2(int number, unsigned first, unsigned second)
{
    __asm__ volatile (
        "pushl %[second]\n\t"
        "pushl %[first]\n\t"
        "int $0x80\n\t"
        "addl $8, %%esp"
        : "+a" (number)
        : [first] "r" (first), [second] "r" (second)
        : "cc", "memory"
    );
    return number;
}

// Use print for test labels because both profiles are allowed to call it.
static void print(const char *text)
{
    int number = SYS_PRINT;
    __asm__ volatile (
        "pushl %[text]\n\t"
        "int $0x80\n\t"
        "addl $4, %%esp"
        : "+a" (number)
        : [text] "r" (text)
        : "cc", "memory"
    );
}

// Expected errors count as PASS when the kernel returns the correct code.
static int check(int passed, const char *pass, const char *fail)
{
    print(passed ? pass : fail);
    return !passed;
}
