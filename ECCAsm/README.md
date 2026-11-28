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

## In edb

`make debug` opens the demo with symbols: break on `mod_mul` and watch
the group law execute one field operation at a time, or break on
`mod_inverse` and single-step the square-and-multiply loop.
`-no-pie` keeps addresses stable between runs, same trick as the EDB
crackme project.
