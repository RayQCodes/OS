[BITS 32]

SYS_SUM equ 0
SYS_PRINT equ 1
SYS_WRITE equ 2
SYS_GETPID equ 3
SYS_CHECKSUM equ 4
SYS_AUDIT_VIEW equ 6
EINVARG equ -2
EUNIMP equ -7
EACCESS equ -9

%macro print 1
    push dword %1
    mov eax, SYS_PRINT
    int 0x80
    add esp, 4
%endmacro

%macro buffer_call 3
    push dword %3
    push dword %2
    mov eax, %1
    int 0x80
    add esp, 8
%endmacro

section .asm
global _start

_start:
    print heading
    mov eax, SYS_GETPID
    int 0x80
    mov esi, eax

    ; The same write request succeeds as PID 0 and is denied as PID 1.
    buffer_call SYS_WRITE, sample, 5
    test esi, esi
    jnz .restricted
    cmp eax, 5
    jne .fail
    print allowed
    jmp .common
.restricted:
    cmp esi, 1
    jne .fail
    cmp eax, EACCESS
    jne .fail
    print denied

    ; Policy wins even when the denied call has an invalid argument.
    buffer_call SYS_WRITE, 0, 1
    cmp eax, EACCESS
    jne .fail

.common:
    ; Checksum remains allowed, with normal Phase 3 argument validation.
    buffer_call SYS_CHECKSUM, sample, 5
    cmp eax, 481
    jne .fail
    buffer_call SYS_CHECKSUM, 0, 1
    cmp eax, EINVARG
    jne .fail

    ; Preserve all 32-bit sum values, including the bit pattern for -2.
    push dword -2
    push dword 0
    mov eax, SYS_SUM
    int 0x80
    add esp, 8
    cmp eax, -2
    jne .fail

    ; This signed ID must be recorded as unknown rather than indexing the table.
    mov eax, -1
    int 0x80
    cmp eax, EUNIMP
    jne .fail

    ; Display the recent caller-owned records and check the number displayed.
    mov eax, SYS_AUDIT_VIEW
    int 0x80
    cmp eax, 8
    jne .fail
    print finished
    jmp $

.fail:
    print failed
    jmp $

section .data
heading db 'Phase 4 syscall security demo', 10, 0
sample db 'PeachOS'
allowed db ' <- PASS standard write returned 5', 10, 0
denied db 'PASS restricted write denied (-9)', 10, 0
finished db 'PASS Phase 4 demo complete.', 10, 0
failed db 'FAIL Phase 4 syscall check', 10, 0
