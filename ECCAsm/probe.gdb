# probe.gdb -- scripted GDB tour of the assembly layer.
#
# Usage:  make gdb        (or: gdb -q -x probe.gdb)
#
# Breakpoint numbers used below are deterministic because they are
# created in order: 1 = start's temp bp, 2-3 = tbreaks, 4-6 = counters.

file ecc_demo
set pagination off
set confirm off

echo \n===[1] Hand-written assembly as GDB sees it =====================\n
start < /dev/null
disassemble mod_add
disassemble mod_mul

echo \n===[2] Catch the first modular inversion ========================\n
tbreak mod_inverse
continue
set $a = $rdi
printf "mod_inverse(a = %ld) called from:\n", $a
bt 2
finish
set $inv = $rax
printf "\n  returned a^-1 = %ld\n", $inv
# Verify by calling back into the inferior's own asm:
printf "  in-process check: mod_mul(%ld, %ld) = %ld   <- must be 1\n", $a, $inv, (long)mod_mul($a, $inv)

echo \n===[3] Single-step square-and-multiply ==========================\n
echo (state registers: rbx = base, r12 = result, r13 = exponent)\n
tbreak mod_inverse
continue
printf "inverting a = %ld, exponent 95 = 0b1011111\n\n", $rdi
stepi 6
printf "after prologue : base=%2ld  result=%2ld  exp=%ld\n", $rbx, $r12, $r13
stepi 10
printf "a few steps in : base=%2ld  result=%2ld  exp=%ld\n", $rbx, $r12, $r13
stepi 20
printf "later          : base=%2ld  result=%2ld  exp=%ld   (exp halves each round)\n", $rbx, $r12, $r13

echo \n===[4] Count field ops for the rest of the run ==================\n
break mod_add
break mod_sub
break mod_mul
ignore 4 10000000
ignore 5 10000000
ignore 6 10000000
continue
printf "\nAsm-layer calls from here to exit (group walk + ECDH):\n"
info breakpoints
quit
