#!/usr/bin/env python3
"""Explore the curve y^2 = x^3 + 3x + 2 over F_97.

Prints an ASCII scatter plot of all points, lists them, and walks the
cyclic group G, 2G, 3G, ... so you can see the structure with your eyes.
"""

from ecc import P, A, B, N, G, O, add, mul, all_points, point_order


def scatter(pts):
    """ASCII plot: x to the right, y upward. Note the y -> P - y symmetry."""
    grid = [["." for _ in range(P)] for _ in range(P)]
    for x, y in pts:
        grid[y][x] = "*"
    print(f"\n  y^2 ≡ x^3 + {A}x + {B}  (mod {P})   -- {len(pts)} affine points\n")
    for y in range(P - 1, -1, -1):
        print(f"{y:3d} " + "".join(grid[y]))
    print("    " + "".join(str(x % 10) for x in range(P)))


def main():
    pts = all_points()
    scatter(pts)

    print(f"\nTotal points: {len(pts)} affine + 1 at infinity = {N} (prime!)")
    print(f"Since N = {N} is prime, EVERY point generates the whole group.\n")

    print(f"Walking the group: k*G for G = {G}")
    acc = O
    for k in range(1, N + 1):
        acc = add(acc, G)
        label = "O  (back to identity -- the group is cyclic!)" if acc is O else str(acc)
        if k <= 10 or k >= N - 2:
            print(f"  {k:3d} * G = {label}")
        elif k == 11:
            print("   ...")
        assert acc == mul(k, G)   # double-and-add agrees with repeated addition

    # Symmetry check: points come in pairs (x, y), (x, -y)
    print("\nEvery point (x, y) has a mirror (x, 97 - y): P + (-P) = O.")
    x, y = G
    print(f"  G = {G},  -G = {(x, P - y)},  G + (-G) = {add(G, (x, P - y))}")


if __name__ == "__main__":
    main()
