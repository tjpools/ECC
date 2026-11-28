// point.cpp -- the group law on y^2 = x^3 + 3x + 2 over F_97.
//
// Every arithmetic operation below is a call into the assembly layer:
// mod_add / mod_sub / mod_mul / mod_inverse. C++ only sequences them.

#include "ecc.h"

bool operator==(const Point &a, const Point &b) {
    if (a.inf || b.inf) return a.inf && b.inf;
    return a.x == b.x && a.y == b.y;
}

bool on_curve(const Point &p) {
    if (p.inf) return true;
    long rhs = mod_add(mod_mul(mod_mul(p.x, p.x), p.x), mod_add(mod_mul(A, p.x), B));
    return mod_mul(p.y, p.y) == rhs;
}

Point neg(const Point &p) {
    if (p.inf) return O;
    return {p.x, mod_sub(0, p.y), false};
}

Point add(const Point &p, const Point &q) {
    if (p.inf) return q;                        // O + Q = Q
    if (q.inf) return p;                        // P + O = P

    long s;                                     // slope of chord or tangent
    if (p.x == q.x) {
        if (mod_add(p.y, q.y) == 0)
            return O;                           // vertical line: P + (-P) = O
        // tangent: s = (3x^2 + A) / 2y
        s = mod_mul(mod_add(mod_mul(3, mod_mul(p.x, p.x)), A),
                    mod_inverse(mod_add(p.y, p.y)));
    } else {
        // chord: s = (y2 - y1) / (x2 - x1)
        s = mod_mul(mod_sub(q.y, p.y), mod_inverse(mod_sub(q.x, p.x)));
    }

    long x3 = mod_sub(mod_sub(mod_mul(s, s), p.x), q.x);
    long y3 = mod_sub(mod_mul(s, mod_sub(p.x, x3)), p.y);
    return {x3, y3, false};
}

Point mul(long k, const Point &p) {
    k %= N;                                     // scalars live mod the GROUP order
    if (k < 0) k += N;

    Point result = O;
    Point addend = p;
    while (k) {                                 // double-and-add
        if (k & 1) result = add(result, addend);
        addend = add(addend, addend);
        k >>= 1;
    }
    return result;
}
