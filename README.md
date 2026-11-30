# ECC playground over 𝔽₉₇

Elliptic Curve Cryptography small enough to do by hand — twice:

- **Python reference** (this directory): readable, no dependencies,
  protocols and attacks included.
- **[ECCAsm/](./ECCAsm/)**: the same curve, split by language —
  assembly implements `mod_add`, `mod_sub`, `mod_mul`, `mod_inverse`
  (`field.asm`, `inverse.asm`); C++ provides the group law, printing,
  testing, visualization, and file I/O (`point.cpp`, `main.cpp`,
  `tests.cpp`). Both produce identical points.

## The curve

```
y² ≡ x³ + 3x + 2   (mod 97)
```

- **Field:** 𝔽₉₇ — all coordinates are integers mod the prime 97.
- **Group order:** N = 103 points (102 affine + the point at infinity O).
  103 is **prime**, so every point except O generates the entire group.
- Note N ≠ p! Hasse's theorem only promises |N − (p+1)| ≤ 2√p,
  i.e. 79 ≤ N ≤ 117 for p = 97. We deliberately avoided curves with
  N = 97 (order = field size is an "anomalous curve" — a real-world
  cryptographic weakness).
- **Generator:** G = (0, 83), since 83² ≡ 2 ≡ 0³ + 3·0 + 2 (mod 97).

## Run the demos

```sh
make explore    # ASCII plot of all 102 points + walk the cyclic group
make ecdh       # Diffie–Hellman key exchange
make ecdsa      # sign & verify a message
make crack      # recover a private key: brute force + baby-step giant-step
make nonce      # the PS3 break: recover the key from one reused nonce
make web        # interactive curves, scalar walks, and Cayley heatmaps
make test       # unit tests (group axioms, protocols, attacks)
node --test web/test_cayley.js  # Cayley table and interaction tests (Node.js 18+)
```

## The files

| File | What it shows |
|---|---|
| [ecc.py](./ecc.py) | The whole group law in ~60 lines: chord-and-tangent addition, double-and-add scalar multiplication |
| [explore.py](./explore.py) | Enumerates every point, plots them, verifies the group is cyclic |
| [ecdh.py](./ecdh.py) | Shared secret from `a(bG) = b(aG)`; Eve only sees `G, aG, bG` |
| [ecdsa.py](./ecdsa.py) | Textbook ECDSA with SHA-256 reduced mod N |
| [crack.py](./crack.py) | Why 97 is a toy: O(N) and O(√N) discrete-log attacks, instant |
| [nonce_reuse.py](./nonce_reuse.py) | Recover a private key from two signatures sharing a nonce (the PS3 break) |
| [subgroups.py](./subgroups.py) | Point-order census on three curves: the structure theorem E ≅ ℤ/n₁ × ℤ/n₂, Lagrange, and Euler's φ |
| [web/index.html](./web/index.html) | Interactive **group structure lab**: explore three curves, add points, view scalar walks in 2D or 3D, and compare Cayley table heatmaps — **[try it live](https://tjpools.github.io/ECC/web/)** |
| [web/test_cayley.js](./web/test_cayley.js) | Tests for the composite Cayley table and its links to the curve visualization |
| [ECCAsm/](./ECCAsm/) | The group law in assembly — see its [README](./ECCAsm/README.md) |

## The one-paragraph theory

Points on the curve form an **abelian group**: to add P and Q, draw the
line through them, find the third intersection with the curve, and
reflect it over the x-axis. A vertical line "meets the curve at
infinity", which acts as the identity O. Scalar multiplication
`dG = G + G + ... + G` is fast (double-and-add: ~log₂ d steps), but
inverting it — given `G` and `Q = dG`, find `d` — is the **elliptic
curve discrete logarithm problem (ECDLP)**, believed to take ~√N steps.
Over 𝔽₉₇ that is √103 ≈ 10 steps (see `make crack`). Over a 256-bit
prime it is ~2¹²⁸ steps. All of ECC lives in that gap.

## Scalar order and the 3D lift

For a generator G, the scalar k is the walk's ordering parameter:
`G, 2G, ..., 102G, O` corresponds to k = 1, 2, ..., 102, 103 on
this curve. Every affine point has a unique scalar index modulo N, but
the 2D coordinates (x, y) do not display that ordering. Recovering k
from Q = kG is the discrete logarithm problem.

The web lab's **3D Walk** plots each affine point as `(x(k), y(k), k)`.
The scalar coordinate makes the sequence explicit; the x and y values
still jump around because of modular arithmetic and the group law. This
is a scalar-indexed lift, not a smooth geometric helix. The 2D projection
may look chaotic, but the walk is a finite deterministic cycle, not chaos
in the dynamical-systems sense. The point at infinity O has no affine
(x, y), so it is marked separately at the start and return of the walk.

## Cayley table heatmaps

Below the interactive curve, the web lab compares the complete addition
tables of three fixed curves, all mod 97: `y² ≡ x³ + 3x + 2` (ℤ/103),
`y² ≡ x³ + 3x + 5` (ℤ/100), and `y² ≡ x³ + x + 17` (ℤ/2 × ℤ/50).
The tables stay visible regardless of which curve is selected above.
Each cell is computed using elliptic-curve addition on its row and column
points, including the identity O. Hover or use the arrow keys to inspect
a cell, its group coordinates, and its point coordinates. Click a cell
or press Enter or Space to select its curve and display that addition on
the grid. If an operand is O, the grid explains the identity instead:
there is no affine chord or tangent to draw. For example, choose row 1
and column 2 in the ℤ/103 table to display the chord for `G + 2G = 3G`
on the first curve; its result is (38, 38). Choosing row 1 and column 1
instead displays the tangent for doubling G.

- For ℤ/103, both axes list `iG` in order. Hue encodes the output index
  `(i + j) mod 103`, making the cyclic shifts visible. Each row is a
  shifted version of the previous row, wrapping at 103.
- For ℤ/100, the axes similarly list `iG` for G = (1, 3), and hue encodes
  `(i + j) mod 100`. Its table also has cyclic bands, although the group
  has proper nontrivial subgroups because 100 is composite.
- For ℤ/2 × ℤ/50, the axes list `aT + kH`, with `a` grouped into two
  blocks and `k = 0, ..., 49`. T has order 2, H has order 50, and T is
  outside the subgroup generated by H. The lab displays the chosen points
  T = (17, 0) and H = (3, 12). Addition in these coordinates is
  `(a, k) + (b, l) = ((a + b) mod 2, (k + l) mod 50)`. Hue encodes the
  output's ℤ/50 coordinate and brightness its ℤ/2 coordinate. In the
  four blocks, the two diagonal blocks have output `a = 0`, and the two
  off-diagonal blocks have output `a = 1`.

Try inspecting `T + T`: the product table gives `(1, 0) + (1, 0)`,
which is `(0, 0)`, the identity O. In every table, the identity row
reproduces the column headings, and every row contains every group
element once. The tables are symmetric across the diagonal because the
groups are abelian.

These are group-coordinate colorings, not the affine coordinates. Their
appearance depends on the chosen generators, ordering, and colors; visual
regularity alone does not measure cryptographic strength. Unlike the 3D
walk, which shows one sequence of multiples, a Cayley table shows every
pairwise sum.

## Exercises

1. **By hand:** compute `G + G` for G = (0, 83) using the tangent rule
   `s = (3x² + a) / 2y mod 97` (you'll need the inverse of 166 mod 97 —
   use the extended Euclidean algorithm). Check against `mul(2, G)`.
2. Change `B = 2` to `B = 7` in [ecc.py](./ecc.py) and rerun
   `make explore`. How many points now? Is the order still prime?
3. In [ecdsa.py](./ecdsa.py), sign **two different messages with the
   same nonce k** and recover the private key from the two signatures
   alone — this is exactly the bug that broke the PlayStation 3.
   (Try it yourself first; the worked solution is
   [nonce_reuse.py](./nonce_reuse.py).)
4. Why does `mul()` reduce the scalar mod N and not mod P?
5. Time `brute_force` vs `bsgs` in [crack.py](./crack.py); estimate the
   wall-clock time for both if N were 2²⁵⁶.

## See also

- [Sascha Grau's elliptic curve plotter](https://graui.de/code/elliptic2/) —
  plots any curve over 𝔽ₚ and tabulates the **complete addition table**
  (the group's Cayley table). Enter a=3, b=2, r=97 to see our curve;
  its table independently confirms every sum our four implementations
  compute (e.g. row (0,83) × column (86,44) → (38,38), our `3G`).

## Do not use this for anything real

Private keys here have ~6.7 bits of entropy. Real curves (P-256,
secp256k1, Curve25519) use ~256-bit primes, constant-time field
arithmetic, and carefully vetted parameters.
