// ecc.h -- the boundary between C++ and assembly.
//
// Assembly implements: mod_add, mod_sub, mod_mul, mod_inverse.
// C++ implements everything else: the group law (point.cpp), and all
// printing / testing / visualization / file I/O (main.cpp, tests.cpp).

#pragma once

// Curve parameters: y^2 = x^3 + Ax + B over F_P, group order N (prime).
constexpr long P = 97;
constexpr long A = 3;
constexpr long B = 2;
constexpr long N = 103;

struct Point {
    long x = 0;
    long y = 0;
    bool inf = true;    // true = point at infinity (group identity)
};

inline constexpr Point O{};                 // identity
inline constexpr Point G{0, 83, false};     // generator: 83^2 = 2 (mod 97)

// --- the assembly layer (field.asm, inverse.asm) ---------------------------
extern "C" {
long mod_reduce(long a);            // a mod P, in [0, P-1]
long mod_add(long a, long b);       // (a + b) mod P
long mod_sub(long a, long b);       // (a - b) mod P
long mod_mul(long a, long b);       // (a * b) mod P
long mod_inverse(long a);           // a^-1 mod P, a != 0
}

// --- the C++ layer (point.cpp) ----------------------------------------------
bool  operator==(const Point &a, const Point &b);
Point neg(const Point &p);                      // (x, y) -> (x, -y)
Point add(const Point &p, const Point &q);      // chord-and-tangent
Point mul(long k, const Point &p);              // double-and-add
bool  on_curve(const Point &p);
