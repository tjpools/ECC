// ecc.h -- C++ view of the assembly ECC core.

#pragma once

// Curve parameters: y^2 = x^3 + Ax + B over F_P, group order N.
constexpr int P = 97;
constexpr int A = 3;
constexpr int B = 2;
constexpr int N = 103;

// Matches the 24-byte layout assumed by point.asm (offsets 0, 8, 16).
struct Point {
    long x;
    long y;
    long inf;   // nonzero = point at infinity (group identity)
};

extern "C" {
// field.asm
long f_reduce(long a);
long f_add(long a, long b);
long f_sub(long a, long b);
long f_mul(long a, long b);
// inverse.asm
long f_inv(long a);
// point.asm (r may alias its inputs)
void pt_add(Point *r, const Point *p, const Point *q);
void pt_mul(Point *r, long k, const Point *p);
}
