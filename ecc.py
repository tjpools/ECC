"""Toy elliptic curve cryptography over the prime field F_97.

Curve:  y^2 ≡ x^3 + 3x + 2  (mod 97)

The group of points (plus the point at infinity O) has prime order 103,
so *every* point except O generates the whole group.

Everything here is deliberately small and readable.  NEVER use this for
real cryptography -- the discrete log over F_97 falls in microseconds.
"""

# ---------------------------------------------------------------------------
# Curve parameters
# ---------------------------------------------------------------------------

P = 97          # field prime:   coordinates live in F_97
A = 3           # curve coefficient a
B = 2           # curve coefficient b
N = 103         # group order (number of points, including infinity) -- prime!

# The point at infinity (identity element), represented as None.
O = None


def inv_mod(k: int, m: int = P) -> int:
    """Modular inverse of k mod m (m prime), via Fermat's little theorem."""
    k %= m
    if k == 0:
        raise ZeroDivisionError("inverse of 0 does not exist")
    return pow(k, m - 2, m)


def is_on_curve(pt) -> bool:
    """True if pt satisfies y^2 ≡ x^3 + Ax + B (mod P), or is infinity."""
    if pt is O:
        return True
    x, y = pt
    return (y * y - (x * x * x + A * x + B)) % P == 0


# ---------------------------------------------------------------------------
# Group law
# ---------------------------------------------------------------------------

def neg(pt):
    """Additive inverse: -(x, y) = (x, -y)."""
    if pt is O:
        return O
    x, y = pt
    return (x, (-y) % P)


def add(p1, p2):
    """Add two points using the chord-and-tangent rule."""
    assert is_on_curve(p1) and is_on_curve(p2)

    if p1 is O:
        return p2
    if p2 is O:
        return p1

    x1, y1 = p1
    x2, y2 = p2

    if x1 == x2 and (y1 + y2) % P == 0:
        # Vertical line: P + (-P) = O
        return O

    if p1 == p2:
        # Tangent line (doubling): slope = (3x^2 + A) / 2y
        s = (3 * x1 * x1 + A) * inv_mod(2 * y1) % P
    else:
        # Chord: slope = (y2 - y1) / (x2 - x1)
        s = (y2 - y1) * inv_mod(x2 - x1) % P

    x3 = (s * s - x1 - x2) % P
    y3 = (s * (x1 - x3) - y1) % P
    return (x3, y3)


def mul(k: int, pt):
    """Scalar multiplication k * pt via double-and-add (binary method)."""
    assert is_on_curve(pt)
    k %= N                     # scalars live mod the group order
    result = O
    addend = pt
    while k:
        if k & 1:
            result = add(result, addend)
        addend = add(addend, addend)
        k >>= 1
    return result


# ---------------------------------------------------------------------------
# Point enumeration & helpers
# ---------------------------------------------------------------------------

def all_points():
    """Every affine point on the curve (brute force over all x, y)."""
    pts = []
    for x in range(P):
        rhs = (x * x * x + A * x + B) % P
        for y in range(P):
            if (y * y) % P == rhs:
                pts.append((x, y))
    return pts


def point_order(pt) -> int:
    """Smallest k > 0 with k * pt = O (naive repeated addition)."""
    if pt is O:
        return 1
    k, acc = 1, pt
    while acc is not O:
        acc = add(acc, pt)
        k += 1
    return k


# A fixed generator used by the demos: the curve point with smallest x.
G = (0, 83)     # 83^2 = 6889 = 71*97 + 2  ->  y^2 = 2 = 0^3 + 3*0 + 2  ✓


if __name__ == "__main__":
    pts = all_points()
    print(f"Curve: y^2 ≡ x^3 + {A}x + {B}  (mod {P})")
    print(f"Affine points: {len(pts)}   (+ infinity = {len(pts) + 1} = N)")
    print(f"Generator G = {G}, order {point_order(G)}")
