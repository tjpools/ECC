#!/usr/bin/env python3
"""The PS3 break: recover an ECDSA private key from TWO signatures that
reused the same nonce k.

Given signatures (r, s1) on z1 and (r, s2) on z2 with the same k
(same k  =>  same r = x-coord of kG -- that's the tell):

    s1 = k^-1 (z1 + r d)        s2 = k^-1 (z2 + r d)      (mod N)

Subtract:   s1 - s2 = k^-1 (z1 - z2)
    =>      k = (z1 - z2) / (s1 - s2)                     (mod N)
    =>      d = (s1 k - z1) / r                           (mod N)

Eve needs only the two signatures and the two message hashes.
Sony's PS3 firmware signer used a CONSTANT k. This is what happened.
"""

import secrets

from ecc import N, G, mul, inv_mod
from ecdsa import h, verify


def sign_with_nonce(priv: int, message: bytes, k: int):
    """Textbook ECDSA signing, but k is caller-supplied. The bug."""
    z = h(message)
    r = mul(k, G)[0] % N
    s = inv_mod(k, N) * (z + r * priv) % N
    return r, s


def main():
    d = secrets.randbelow(N - 1) + 1           # victim's private key
    pub = mul(d, G)
    while True:                                # the reused nonce (valid: r != 0)
        k = secrets.randbelow(N - 1) + 1
        if mul(k, G)[0] % N != 0:
            break

    m1 = b"Firmware update 3.55"
    m2 = b"Firmware update 3.56"
    r1, s1 = sign_with_nonce(d, m1, k)
    r2, s2 = sign_with_nonce(d, m2, k)

    print(f"Victim signs two messages, reusing nonce k (secret d = {d}):")
    print(f"  sig1 = (r={r1}, s={s1})  on '{m1.decode()}'")
    print(f"  sig2 = (r={r2}, s={s2})  on '{m2.decode()}'")
    print(f"\nEve notices r1 == r2 ({r1} == {r2}) -> same nonce. Attack:")

    # --- everything below uses ONLY public data -------------------------
    z1, z2 = h(m1), h(m2)
    k_rec = (z1 - z2) * inv_mod(s1 - s2, N) % N
    d_rec = (s1 * k_rec - z1) * inv_mod(r1, N) % N

    print(f"  k = (z1-z2)/(s1-s2) = {k_rec}")
    print(f"  d = (s1*k - z1)/r   = {d_rec}")

    assert k_rec == k and d_rec == d
    print(f"\nPrivate key recovered: d = {d_rec}. No curve attack needed --")
    print("the math is pure algebra mod N, and it works at ANY key size.")
    print("(This is how the PS3's firmware signing key was extracted, 2010.)")

    # Prove it: forge a signature on a new message with the stolen key.
    forged = sign_with_nonce(d_rec, b"Homebrew firmware", 5)
    print(f"\nForged signature with stolen key verifies: "
          f"{verify(pub, b'Homebrew firmware', forged)}")


if __name__ == "__main__":
    main()
