# ECCAsm — the curve in x86-64 assembly

The same curve, `y² = x³ + 3x + 2 (mod 97)`, with all the math written
in NASM and only the I/O in C++. Companion to the Python reference
implementation one directory up — both produce identical points.

## Layers

| File | Contents |
|---|---|
| [field.asm](./field.asm) | `f_reduce`, `f_add`, `f_sub`, `f_mul` — arithmetic in 𝔽₉₇ via `idiv` |
| [inverse.asm](./inverse.asm) | `f_inv` — Fermat's little theorem, a⁹⁵ by square-and-multiply |
| [point.asm](./point.asm) | `pt_add` (chord-and-tangent) and `pt_mul` (double-and-add) |
| [ecc.h](./ecc.h) | the C++ view: `Point {x, y, inf}` + `extern "C"` prototypes |
| [main.cpp](./main.cpp) | demo: enumerate the curve, walk k·G, run ECDH |
| [tests.cpp](./tests.cpp) | ~50,000 exhaustive checks (every field pair, every point pair, every scalar) |

## Build & run

```sh
make          # nasm -f elf64 -g -F dwarf, g++ -no-pie
make test     # ./ecc_tests — group axioms, exhaustively
make run      # ./ecc_demo  — curve walk + ECDH
make debug    # open the demo in edb (flatpak)
```

## ABI notes (the interesting part)

- **System V AMD64**: integer args arrive in `rdi, rsi, rdx`; return in
  `rax`. `Point*` is just a pointer to three contiguous qwords
  (offsets 0, 8, 16) — the C++ struct and the asm agree by convention,
  nothing checks it for you.
- **Callee-saved registers** (`rbx, rbp, r12–r15`) hold the point
  coordinates across the many `call f_mul` / `call f_inv` sites in
  `pt_add`. Caller-saved registers would be clobbered.
- **Stack alignment**: `rsp` must be ≡ 0 (mod 16) at every `call`.
  Count the pushes in each prologue — that's what the odd `sub rsp, 8`
  in `pt_add` is for.
- **`idiv` clobbers `rdx`** — which is also the 3rd argument register.
  `pt_mul` must stash the point pointer before reducing k mod 103.
  (Classic bug; find the comment.)
- `pt_add(&p, &p, &p)` works because all coordinates are loaded into
  registers *before* anything is stored — aliasing-safe by design.

## In edb

`make debug` opens the demo with symbols: set a breakpoint on `pt_add`
and watch the chord-and-tangent rule execute one `f_mul` at a time.
`-no-pie` keeps addresses stable between runs, same trick as the EDB
crackme project.
