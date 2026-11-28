#!/usr/bin/env python3
"""Toy ECDSA (Elliptic Curve Digital Signature Algorithm) over F_97.

Signs a message with a private scalar; anyone with the public point can
verify.  The hash is truncated SHA-256 reduced mod N -- fine for a toy,
laughable for production.
"""

import hashlib
import secrets

from ecc import N, G, O, add, mul, inv_mod


def h(message: bytes) -> int:
    """Hash message to an integer in [0, N)."""
    return int.from_bytes(hashlib.sha256(message).digest(), "big") % N


def sign(priv: int, message: bytes):
    z = h(message)
    while True:
        k = secrets.randbelow(N - 1) + 1     # per-signature nonce -- NEVER reuse!
        x, _ = mul(k, G)
        r = x % N
        if r == 0:
            continue
        s = inv_mod(k, N) * (z + r * priv) % N
        if s == 0:
            continue
        return r, s


def verify(pub, message: bytes, sig) -> bool:
    r, s = sig
    if not (1 <= r < N and 1 <= s < N):
        return False
    z = h(message)
    w = inv_mod(s, N)
    u1 = z * w % N
    u2 = r * w % N
    pt = add(mul(u1, G), mul(u2, pub))
    if pt is O:
        return False
    return pt[0] % N == r


def main():
    priv = secrets.randbelow(N - 1) + 1
    pub = mul(priv, G)
    print(f"Private key d = {priv}")
    print(f"Public  key Q = dG = {pub}\n")

    msg = b"Attack at dawn"
    r, s = sign(priv, msg)
    print(f"Message:   {msg.decode()}")
    print(f"Signature: (r={r}, s={s})\n")

    print(f"Verify with correct message:  {verify(pub, msg, (r, s))}")
    print(f"Verify with tampered message: {verify(pub, b'Attack at dusk', (r, s))}")
    print(f"Verify with tampered sig:     {verify(pub, msg, (r, (s + 1) % N))}")


if __name__ == "__main__":
    main()
