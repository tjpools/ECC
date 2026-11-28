; field.asm -- arithmetic in the prime field F_97
;
; System V AMD64 ABI: integer args in rdi, rsi; return in rax.
; All functions return a canonical representative in [0, 96].
; Inputs may be any 64-bit signed value small enough that the
; intermediate (sum / difference / product) does not overflow.

%define P 97

global f_reduce
global f_add
global f_sub
global f_mul

section .text

; long f_reduce(long a) -- a mod P, mapped into [0, P-1]
f_reduce:
    mov     rax, rdi
    cqo                         ; sign-extend rax into rdx:rax
    mov     rcx, P
    idiv    rcx                 ; rdx = remainder (sign follows dividend)
    mov     rax, rdx
    test    rax, rax
    jns     .done
    add     rax, P              ; lift negative remainder into [0, P-1]
.done:
    ret

; long f_add(long a, long b) -- (a + b) mod P
f_add:
    lea     rdi, [rdi + rsi]
    jmp     f_reduce

; long f_sub(long a, long b) -- (a - b) mod P
f_sub:
    sub     rdi, rsi
    jmp     f_reduce

; long f_mul(long a, long b) -- (a * b) mod P
f_mul:
    imul    rdi, rsi
    jmp     f_reduce
