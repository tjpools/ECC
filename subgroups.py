#!/usr/bin/env python3
"""The structure theorem, by census: E(F_p) is always Z/n1 or Z/n1 x Z/n2.

For each curve we compute the order of EVERY point and tabulate. Two facts
to watch:
  * Lagrange: every order divides N.
  * The count of points with order exactly d is phi(d) per cyclic subgroup
    of size d -- the histogram fingerprint tells you the group.
  * A curve has 3 points of order 2 exactly when the cubic splits
    completely mod p (order-2 points are the y = 0 roots). Full 2-torsion
    => the group cannot be cyclic.
"""

from collections import Counter

P = 97

# (a, b, expected structure)
CURVES = [
    (3, 2,  "Z/103        (cyclic, prime order)"),
    (3, 5,  "Z/100        (cyclic, composite)"),
    (1, 17, "Z/2 x Z/50   (NOT cyclic: full 2-torsion)"),
]


def curve_points(a, b):
    sqrt = {}
    for y in range(P):
        sqrt.setdefault(y * y % P, []).append(y)
    return [(x, y) for x in range(P) for y in sqrt.get((x**3 + a*x + b) % P, [])]


def add(p1, p2, a):
    if p1 is None: return p2
    if p2 is None: return p1
    x1, y1 = p1; x2, y2 = p2
    if x1 == x2 and (y1 + y2) % P == 0:
        return None
    if p1 == p2:
        s = (3*x1*x1 + a) * pow(2*y1, P-2, P) % P
    else:
        s = (y2 - y1) * pow(x2 - x1, P-2, P) % P
    x3 = (s*s - x1 - x2) % P
    return (x3, (s*(x1 - x3) - y1) % P)


def order(pt, a):
    k, acc = 1, pt
    while acc is not None:
        acc = add(acc, pt, a)
        k += 1
    return k


def main():
    for a, b, structure in CURVES:
        pts = curve_points(a, b)
        n = len(pts) + 1
        hist = Counter(order(pt, a) for pt in pts)
        two_torsion = [pt for pt in pts if pt[1] == 0]

        print(f"y^2 ≡ x^3 + {a}x + {b}  (mod {P})   N = {n}   ->  {structure}")
        print(f"  order histogram (all orders divide {n} -- Lagrange):")
        for d in sorted(hist):
            bar = "#" * (hist[d] // 2 or 1)
            print(f"    order {d:3d}: {hist[d]:3d} points  {bar}")
        gens = hist.get(n, 0)
        print(f"  generators (order {n}): {gens}"
              + ("  -- no single point generates!" if gens == 0 else ""))
        print(f"  points with y = 0 (order 2): {two_torsion}\n")


if __name__ == "__main__":
    main()
