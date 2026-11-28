; field.asm -- arithmetic in the prime field F_97
;
; The assembly layer implements exactly four primitives:
;     mod_add, mod_sub, mod_mul   (here)
;     mod_inverse                 (inverse.asm)
; Everything above them -- points, protocols, printing -- lives in C++.
;
; System V AMD64 ABI: integer args in rdi, rsi; return in rax.
; All functions return a canonical representative in [0, 96].

%define P 97

global mod_reduce
global mod_add
global mod_sub
global mod_mul

section .text

; long mod_reduce(long a) -- a mod P, mapped into [0, P-1]
mod_reduce:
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

; long mod_add(long a, long b) -- (a + b) mod P
mod_add:
    lea     rdi, [rdi + rsi]
    jmp     mod_reduce

; long mod_sub(long a, long b) -- (a - b) mod P
mod_sub:
    sub     rdi, rsi
    jmp     mod_reduce

; long mod_mul(long a, long b) -- (a * b) mod P
mod_mul:
    imul    rdi, rsi
    jmp     mod_reduce
