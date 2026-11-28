#!/usr/bin/env python3
"""Break the toy curve: solve the discrete log Q = dG over F_97.

Two attacks:
  1. Brute force      -- O(N) additions
  2. Baby-step giant-step (BSGS) -- O(sqrt(N)) time and memory

Both are instant for N = 103.  For a real curve (N ~ 2^256), brute force
needs ~2^256 steps and BSGS ~2^128 -- more steps than atoms in the
observable universe.  That gap IS elliptic curve cryptography.
"""

import math
import secrets

from ecc import N, G, O, add, mul, neg


def brute_force(Q):
    """Try d = 0, 1, 2, ... until dG = Q."""
    acc, steps = O, 0
    for d in range(N):
        if acc == Q:
            return d, steps
        acc = add(acc, G)
        steps += 1
    raise ValueError("no discrete log found (Q not in the group?)")


def bsgs(Q):
    """Baby-step giant-step: write d = i*m + j, with m = ceil(sqrt(N)).

    Baby steps:  table of jG for j in [0, m)
    Giant steps: check Q - i*(mG) against the table for i in [0, m)
    """
    m = math.isqrt(N) + 1
    baby = {}
    acc, steps = O, 0
    for j in range(m):
        baby[acc] = j
        acc = add(acc, G)
        steps += 1

    minus_mG = neg(mul(m, G))
    gamma = Q
    for i in range(m):
        steps += 1
        if gamma in baby:
            return (i * m + baby[gamma]) % N, steps
        gamma = add(gamma, minus_mG)
    raise ValueError("no discrete log found (Q not in the group?)")


def main():
    d = secrets.randbelow(N - 1) + 1
    Q = mul(d, G)
    print(f"Victim's public key: Q = {Q}   (secret d = {d}, shh...)\n")

    found, steps = brute_force(Q)
    print(f"Brute force : d = {found:3d}  in {steps:3d} point additions")

    found, steps = bsgs(Q)
    print(f"BSGS        : d = {found:3d}  in {steps:3d} point operations"
          f"  (~2*sqrt({N}))")

    assert found == d
    print(f"\nRecovered the private key. N = {N} is tiny.")
    print("Real curves use N ~ 2^256: brute force ~2^256 steps, "
          "BSGS ~2^128 steps + 2^128 memory. Both impossible.")


if __name__ == "__main__":
    main()
