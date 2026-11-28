#!/usr/bin/env python3
"""Toy Elliptic Curve Diffie-Hellman (ECDH) over F_97.

Alice and Bob agree on a shared secret over an open channel.  Eve sees
everything on the wire -- but recovering the secret requires solving the
elliptic curve discrete log problem (ECDLP).  Over F_97 that's trivial
(see crack.py); over a 256-bit field it's believed intractable.
"""

import secrets

from ecc import N, G, mul


def keygen(name):
    priv = secrets.randbelow(N - 1) + 1      # private scalar in [1, N-1]
    pub = mul(priv, G)                       # public point
    print(f"{name:5s} private d = {priv:3d}   (kept secret)")
    print(f"{name:5s} public  Q = dG = {pub}   (sent on the wire)")
    return priv, pub


def main():
    print(f"Public parameters: curve over F_97, G = {G}, order N = {N}\n")

    alice_priv, alice_pub = keygen("Alice")
    bob_priv, bob_pub = keygen("Bob")

    # Each side multiplies the OTHER's public point by their OWN private key.
    alice_secret = mul(alice_priv, bob_pub)
    bob_secret = mul(bob_priv, alice_pub)

    print(f"\nAlice computes a * (bG) = {alice_secret}")
    print(f"Bob   computes b * (aG) = {bob_secret}")
    assert alice_secret == bob_secret
    print(f"\nShared secret: {alice_secret}  -- same on both sides, since")
    print("a(bG) = (ab)G = b(aG).  Eve saw only G, aG, bG.")


if __name__ == "__main__":
    main()
