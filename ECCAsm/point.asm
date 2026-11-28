; point.asm -- group law on y^2 = x^3 + 3x + 2 over F_97
;
; A point is the C struct { long x; long y; long inf; } (24 bytes):
;   offset  0: x        offset 8: y        offset 16: inf (nonzero = point
;                                                     at infinity, identity)
;
;   void pt_add(Point *r, const Point *p, const Point *q);   r may alias p/q
;   void pt_mul(Point *r, long k, const Point *p);           double-and-add
;
; Chord-and-tangent rule:
;   chord    (P != Q):  s = (y2 - y1) / (x2 - x1)
;   tangent  (P == Q):  s = (3*x1^2 + A) / (2*y1)
;   x3 = s^2 - x1 - x2,   y3 = s*(x1 - x3) - y1

%define P   97
%define A   3
%define N   103                 ; group order (prime)

extern f_add
extern f_sub
extern f_mul
extern f_inv

global pt_add
global pt_mul

section .text

; ---------------------------------------------------------------------------
; void pt_add(Point *r, const Point *p1, const Point *p2)
; ---------------------------------------------------------------------------
pt_add:
    push    rbp
    push    rbx
    push    r12
    push    r13
    push    r14
    push    r15
    sub     rsp, 8              ; 6 pushes + 8 keeps calls 16-byte aligned

    mov     rbp, rdi            ; destination

    cmp     qword [rsi + 16], 0
    jne     .copy_p2            ; O + Q = Q
    cmp     qword [rdx + 16], 0
    jne     .copy_p1            ; P + O = P

    ; Load coordinates into callee-saved registers (so r may alias p1/p2).
    mov     rbx, [rsi]          ; x1
    mov     r12, [rsi + 8]      ; y1
    mov     r13, [rdx]          ; x2
    mov     r14, [rdx + 8]      ; y2

    cmp     rbx, r13
    jne     .chord

    ; Same x: either P + (-P) = O (vertical line) or a doubling.
    ; Coordinates are reduced, so y1 + y2 = 0 (mod 97) iff sum is 0 or 97.
    lea     rax, [r12 + r14]
    test    rax, rax
    jz      .infinity
    cmp     rax, P
    je      .infinity

.double:
    ; s = (3*x1^2 + A) * inv(2*y1)
    mov     rdi, rbx
    mov     rsi, rbx
    call    f_mul               ; x1^2
    mov     rdi, rax
    mov     rsi, 3
    call    f_mul               ; 3*x1^2
    mov     rdi, rax
    mov     rsi, A
    call    f_add               ; 3*x1^2 + A
    mov     r15, rax
    lea     rdi, [r12 + r12]    ; 2*y1
    call    f_inv
    mov     rdi, r15
    mov     rsi, rax
    call    f_mul
    mov     r15, rax            ; s
    jmp     .combine

.chord:
    ; s = (y2 - y1) * inv(x2 - x1)
    mov     rdi, r14
    mov     rsi, r12
    call    f_sub
    mov     r15, rax
    mov     rdi, r13
    mov     rsi, rbx
    call    f_sub
    mov     rdi, rax
    call    f_inv
    mov     rdi, r15
    mov     rsi, rax
    call    f_mul
    mov     r15, rax            ; s

.combine:
    ; x3 = s^2 - x1 - x2
    mov     rdi, r15
    mov     rsi, r15
    call    f_mul
    mov     rdi, rax
    mov     rsi, rbx
    call    f_sub
    mov     rdi, rax
    mov     rsi, r13
    call    f_sub
    mov     r13, rax            ; x3 (x2 no longer needed)

    ; y3 = s * (x1 - x3) - y1
    mov     rdi, rbx
    mov     rsi, r13
    call    f_sub
    mov     rdi, r15
    mov     rsi, rax
    call    f_mul
    mov     rdi, rax
    mov     rsi, r12
    call    f_sub

    mov     [rbp], r13          ; r->x = x3
    mov     [rbp + 8], rax      ; r->y = y3
    mov     qword [rbp + 16], 0
    jmp     .ret

.infinity:
    mov     qword [rbp], 0
    mov     qword [rbp + 8], 0
    mov     qword [rbp + 16], 1
    jmp     .ret

.copy_p2:
    mov     rax, [rdx]
    mov     [rbp], rax
    mov     rax, [rdx + 8]
    mov     [rbp + 8], rax
    mov     rax, [rdx + 16]
    mov     [rbp + 16], rax
    jmp     .ret

.copy_p1:
    mov     rax, [rsi]
    mov     [rbp], rax
    mov     rax, [rsi + 8]
    mov     [rbp + 8], rax
    mov     rax, [rsi + 16]
    mov     [rbp + 16], rax

.ret:
    add     rsp, 8
    pop     r15
    pop     r14
    pop     r13
    pop     r12
    pop     rbx
    pop     rbp
    ret

; ---------------------------------------------------------------------------
; void pt_mul(Point *r, long k, const Point *p)
;
; Double-and-add: walk the bits of k from least to most significant.
; Scalars are reduced mod N = 103 first (the group order, NOT the field
; prime -- adding a point to itself N times gives the identity).
; ---------------------------------------------------------------------------
pt_mul:
    push    rbx
    push    r12
    push    r13                 ; 3 pushes: aligned at calls
    sub     rsp, 48             ; two local Points: result, addend

    mov     rbx, rdi            ; destination
    mov     r13, rdx            ; p (idiv clobbers rdx!)

    ; k mod N, lifted into [0, N-1]
    mov     rax, rsi
    cqo
    mov     rcx, N
    idiv    rcx
    mov     r12, rdx
    test    r12, r12
    jns     .kpos
    add     r12, N
.kpos:

    ; result = O
    mov     qword [rsp], 0
    mov     qword [rsp + 8], 0
    mov     qword [rsp + 16], 1
    ; addend = *p
    mov     rax, [r13]
    mov     [rsp + 24], rax
    mov     rax, [r13 + 8]
    mov     [rsp + 32], rax
    mov     rax, [r13 + 16]
    mov     [rsp + 40], rax

.loop:
    test    r12, r12
    jz      .done
    test    r12, 1
    jz      .dbl
    lea     rdi, [rsp]          ; result = result + addend
    lea     rsi, [rsp]
    lea     rdx, [rsp + 24]
    call    pt_add
.dbl:
    lea     rdi, [rsp + 24]     ; addend = addend + addend
    lea     rsi, [rsp + 24]
    lea     rdx, [rsp + 24]
    call    pt_add
    shr     r12, 1
    jmp     .loop

.done:
    mov     rax, [rsp]
    mov     [rbx], rax
    mov     rax, [rsp + 8]
    mov     [rbx + 8], rax
    mov     rax, [rsp + 16]
    mov     [rbx + 16], rax

    add     rsp, 48
    pop     r13
    pop     r12
    pop     rbx
    ret
