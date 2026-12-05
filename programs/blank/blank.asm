[BITS 32]

SYS_SUM equ 0
SYS_PRINT equ 1
SYS_WRITE equ 2
SYS_GETPID equ 3
SYS_CHECKSUM equ 4
EINVARG equ -2
EUNIMP equ -7

%macro print 1
    push dword %1
    mov eax, SYS_PRINT
    int 0x80
    add esp, 4
%endmacro

%macro buffer_call 3
    push dword %3                 ; Length, then address at the top of the stack.
    push dword %2
    mov eax, %1
    int 0x80
    add esp, 8
%endmacro

section .asm
global _start

_start:
    print heading
    push dword 20
    push dword 22
    mov eax, SYS_SUM
    int 0x80
    add esp, 8
    cmp eax, 42
    jne .fail
    print sum_ok

    buffer_call SYS_WRITE, sample, 5
    cmp eax, 5
    jne .fail
    print write_ok

    mov eax, SYS_GETPID
    int 0x80
    test eax, eax                 ; blank.bin is the first process, in slot 0.
    jnz .fail
    print pid_ok

    buffer_call SYS_CHECKSUM, cross_page, 4
    cmp eax, 266                  ; ASCII A + B + C + D, across two pages.
    jne .fail
    print checksum_ok

    buffer_call SYS_WRITE, sample, 1025
    cmp eax, EINVARG
    jne .fail
    print limit_ok

    push dword no_terminator
    mov eax, SYS_PRINT
    int 0x80
    add esp, 4
    cmp eax, EINVARG
    jne .fail
    print string_ok

    buffer_call SYS_CHECKSUM, 0, 1
    cmp eax, EINVARG
    jne .fail
    print null_ok

    mov eax, 5                    ; An unregistered syscall number.
    int 0x80
    cmp eax, EUNIMP
    jne .fail
    print unknown_ok

    print finished
    jmp $
.fail:
    print failed
    jmp $

section .data align=4096

heading db 'PeachOS syscall demo', 10, 0
sum_ok db 'PASS sum returned 42', 10, 0
sample db 'PeachOS'
write_ok db ' <- PASS write returned 5 and printed exactly 5 bytes', 10, 0
pid_ok db 'PASS getpid returned 0', 10, 0
checksum_ok db 'PASS checksum across two pages returned 266', 10, 0
limit_ok db 'PASS write rejected an oversized request', 10, 0
string_ok db 'PASS print rejected an unterminated string', 10, 0
null_ok db 'PASS checksum rejected a null buffer', 10, 0
unknown_ok db 'PASS dispatcher rejected an unknown syscall', 10, 0
finished db 'PASS valid print after rejected requests. Demo complete.', 10, 0
failed db 'FAIL unexpected syscall result', 10, 0
no_terminator times 1024 db 'X'

; Position the first two bytes at the end of one mapped user page.
times 4094 - ($ - $$) db 0
cross_page db 'ABCD'
