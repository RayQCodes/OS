[BITS 32]
global _start

SYS_SUM equ 0
SYS_PRINT equ 1
ITERATIONS equ 10000
SAMPLES equ 5
WARMUP_ITERATIONS equ 1000

section .asm

_start:
    mov ecx, WARMUP_ITERATIONS
    call batch
    mov edi, SAMPLES
.sample:
    ; CPUID orders RDTSC with respect to both ends of the batch.
    xor eax, eax
    cpuid
    rdtsc
    mov esi, eax
    mov ecx, ITERATIONS
    call batch
    xor eax, eax
    cpuid
    rdtsc
    sub eax, esi

    ; Convert the low 32 bits of the elapsed TSC to eight hex digits.
    mov ecx, 8
.hex:
    mov edx, eax
    and edx, 15
    mov dl, [digits + edx]
    mov [line + ecx - 1], dl
    shr eax, 4
    loop .hex

    push dword line
    mov eax, SYS_PRINT
    int 0x80
    add esp, 4
    dec edi
    jnz .sample
    jmp $

batch:
    push dword 20
    push dword 22
    mov eax, SYS_SUM
    int 0x80
    add esp, 8
    cmp eax, 42
    jne .fail
    loop batch
    ret
.fail:
    push dword failed
    mov eax, SYS_PRINT
    int 0x80
    jmp $

section .data
line db '00000000 TSC ticks per 10000 sum calls', 10, 0
digits db '0123456789abcdef'
failed db 'FAIL sum benchmark returned an unexpected result', 10, 0
