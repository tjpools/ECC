; inverse.asm -- modular inverse in F_97
;
; Fermat's little theorem: for prime p and a != 0 (mod p),
;     a^(p-1) = 1  (mod p)   =>   a^(-1) = a^(p-2) = a^95  (mod p)
;
; Computed with right-to-left binary exponentiation (square-and-multiply),
; the multiplicative twin of the double-and-add loop in point.cpp.

extern mod_mul

global mod_inverse

section .text

; long mod_inverse(long a) -- a^(-1) mod 97, for a != 0 (mod 97)
mod_inverse:
    push    rbx
    push    r12
    push    r13                 ; 3 pushes: stack stays 16-byte aligned at calls

    mov     rbx, rdi            ; base    = a
    mov     r12, 1              ; result  = 1
    mov     r13, 95             ; exponent = P - 2 = 0b1011111

.loop:
    test    r13, 1
    jz      .square
    mov     rdi, r12            ; result = result * base
    mov     rsi, rbx
    call    mod_mul
    mov     r12, rax
.square:
    shr     r13, 1
    jz      .done
    mov     rdi, rbx            ; base = base * base
    mov     rsi, rbx
    call    mod_mul
    mov     rbx, rax
    jmp     .loop

.done:
    mov     rax, r12
    pop     r13
    pop     r12
    pop     rbx
    ret
