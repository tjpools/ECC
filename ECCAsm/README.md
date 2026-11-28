# ECCAsm — assembly field core, C++ everything else

The same curve, `y² = x³ + 3x + 2 (mod 97)`, with a strict division of
labor:

- **Assembly implements** the four field primitives:
  `mod_add`, `mod_sub`, `mod_mul`, `mod_inverse`
- **C++ provides** the group law plus printing, testing, visualization,
  and file I/O

Companion to the Python reference one directory up — both produce
identical points.

## Layers

| File | Layer | Contents |
|---|---|---|
| [field.asm](./field.asm) | asm | `mod_reduce`, `mod_add`, `mod_sub`, `mod_mul` via `idiv` |
| [inverse.asm](./inverse.asm) | asm | `mod_inverse` — Fermat's little theorem, a⁹⁵ by square-and-multiply |
| [ecc.h](./ecc.h) | boundary | curve constants, `Point`, `extern "C"` prototypes |
| [point.cpp](./point.cpp) | C++ | chord-and-tangent `add`, double-and-add `mul` — pure sequencing of `mod_*` calls |
| [main.cpp](./main.cpp) | C++ | printing, ASCII visualization, CSV export (file I/O), ECDH demo |
| [tests.cpp](./tests.cpp) | C++ | ~50,000 exhaustive checks (every field pair, every point pair, every scalar) |

## Build & run

```sh
make                       # nasm -f elf64 -g -F dwarf, g++ -no-pie
make test                  # ./ecc_tests — field layer + group axioms, exhaustively
make run                   # ./ecc_demo  — plot, group walk, ECDH
./ecc_demo points.csv      # also export all 102 points as CSV
make debug                 # open the demo in edb (flatpak)
```

## ABI notes (the interesting part)

- **System V AMD64**: integer args arrive in `rdi, rsi`; return in
  `rax`. The `extern "C"` block in [ecc.h](./ecc.h) is the entire
  contract between the two languages — nothing checks it for you.
- **`idiv` sign semantics**: the remainder follows the *dividend*'s
  sign, so `mod_reduce` must lift negative remainders into `[0, 96]`.
  Forget that and `mod_sub(0, 96)` returns −96 instead of 1.
- **`cqo` before `idiv`**: the dividend is the 128-bit pair `rdx:rax`,
  so `rax` must be sign-extended into `rdx` first — and the remainder
  then comes back *in* `rdx`.
- **Callee-saved registers** (`rbx, r12, r13`) hold the exponentiation
  state in `mod_inverse` across its `call mod_mul` sites; caller-saved
  registers would be clobbered.
- **Stack alignment**: `rsp` must be ≡ 0 (mod 16) at every `call`.
  The three pushes in `mod_inverse` (plus the return address) keep it
  aligned — count them.
- `mod_add`/`mod_sub`/`mod_mul` end with `jmp mod_reduce` rather than a
  call — a tail call: `mod_reduce`'s `ret` returns straight to the C++
  caller.

## Probing with GDB and Ghidra

The binaries are built for inspection (`-g -F dwarf`, `-no-pie`), and
there are scripted harnesses for both tools:

```sh
make gdb        # scripted GDB tour (probe.gdb)
make ghidra     # headless Ghidra -> decompiled asm layer in decomp.c
make debug      # interactive edb (flatpak)
```

**`make gdb`** drives [probe.gdb](./probe.gdb) through four acts:
1. disassemble `mod_add` / `mod_mul` as loaded in memory
2. catch the first `mod_inverse` call (it comes from the tangent-slope
   line in `point.cpp`), `finish` it, then *call back into the
   inferior's own assembly* — `call mod_mul(a, result)` — to verify
   a·a⁻¹ = 1 live
3. single-step the square-and-multiply loop watching `rbx` (base),
   `r12` (result), `r13` (exponent) — you can see the exponent halve
   95 → 47 → 23 → ...
4. silent counting breakpoints on all three field ops — hit counts
   show how many assembly calls one group walk + ECDH costs

**`make ghidra`** runs `analyzeHeadless`, imports `ecc_demo` into a
local project (`ghidra_proj/`, gitignored), and
[ExportDecomp.java](./ExportDecomp.java) dumps the decompiled C of the
whole core to `decomp.c`. The fun part is reading what the decompiler
recovered from your hand-written assembly: `mod_reduce` comes back as
literally `param_1 % 0x61` (0x61 = 97), and `mod_inverse` as a
`while` loop over exponent `0x5f` (= 95) — Fermat, reconstructed from
`idiv` and `shr`. Open the same project in the GUI with
`ghidraRun` → open `ghidra_proj/ECC.gpr`.

## In edb

`make debug` opens the demo with symbols: break on `mod_mul` and watch
the group law execute one field operation at a time, or break on
`mod_inverse` and single-step the square-and-multiply loop.
`-no-pie` keeps addresses stable between runs, same trick as the EDB
crackme project.
