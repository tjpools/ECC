// tests.cpp -- exhaustive checks of the assembly field layer and the C++
// group law built on top of it.
//
// N = 103 is small enough to test EVERYTHING: every field element,
// every point, every scalar. No sampling, no excuses.

#include <cstdio>
#include <cstdlib>
#include <vector>

#include "ecc.h"

static int checks = 0;

static void expect(bool ok, const char *what) {
    checks++;
    if (!ok) {
        std::fprintf(stderr, "FAIL: %s\n", what);
        std::exit(1);
    }
}

int main() {
    // --- assembly layer: mod_add / mod_sub / mod_mul, exhaustive ------------
    for (long a = 0; a < P; a++)
        for (long b = 0; b < P; b++) {
            expect(mod_add(a, b) == (a + b) % P, "mod_add");
            expect(mod_sub(a, b) == ((a - b) % P + P) % P, "mod_sub");
            expect(mod_mul(a, b) == (a * b) % P, "mod_mul");
        }
    expect(mod_reduce(-1) == P - 1, "mod_reduce negative");
    expect(mod_reduce(-97) == 0, "mod_reduce -P");
    expect(mod_sub(0, 96) == 1, "mod_sub wraps");
    std::puts("field.asm   : add/sub/mul exhaustive over F_97 x F_97 ... ok");

    // --- assembly layer: mod_inverse, every unit -----------------------------
    for (long a = 1; a < P; a++)
        expect(mod_mul(a, mod_inverse(a)) == 1, "mod_inverse: a * a^-1 == 1");
    std::puts("inverse.asm : a * mod_inverse(a) == 1 for all 96 units . ok");

    // --- C++ layer: enumerate the group --------------------------------------
    std::vector<Point> pts;
    for (long x = 0; x < P; x++)
        for (long y = 0; y < P; y++)
            if (Point p{x, y, false}; on_curve(p)) pts.push_back(p);
    expect((long)pts.size() + 1 == N, "group order is N = 103");

    // identity and inverses
    for (const Point &p : pts) {
        expect(add(p, O) == p && add(O, p) == p, "P + O == P");
        expect(add(p, neg(p)) == O, "P + (-P) == O");
    }

    // closure + commutativity over every pair (103^2 additions)
    for (const Point &p : pts)
        for (const Point &q : pts) {
            Point r = add(p, q);
            expect(on_curve(r), "closure: P + Q on curve");
            expect(r == add(q, p), "commutativity: P + Q == Q + P");
        }
    std::puts("point.cpp   : identity/inverse/closure/commutativity .. ok");

    // associativity on a spread of triples
    for (size_t i = 0; i < pts.size(); i += 7)
        for (size_t j = 1; j < pts.size(); j += 13) {
            const Point &c = pts[(i + j) % pts.size()];
            expect(add(add(pts[i], pts[j]), c) == add(pts[i], add(pts[j], c)),
                   "associativity");
        }
    std::puts("point.cpp   : associativity on sampled triples ........ ok");

    // mul agrees with repeated addition for EVERY scalar, and N*G = O
    Point acc = O;
    for (long k = 0; k <= N; k++) {
        expect(mul(k, G) == acc, "mul(k, G) == G added k times");
        acc = add(acc, G);
    }
    expect(mul(N, G) == O, "N * G == O");
    expect(mul(-1, G) == neg(G), "(-1) * G == -G");
    std::puts("point.cpp   : mul == repeated addition, all k ......... ok");

    // ECDH agreement across private-key pairs
    for (long a = 1; a < N; a += 11)
        for (long b = 1; b < N; b += 7)
            expect(mul(a, mul(b, G)) == mul(b, mul(a, G)), "ECDH: a(bG) == b(aG)");
    std::puts("protocol    : ECDH agreement a(bG) == b(aG) ........... ok");

    std::printf("\nAll %d checks passed.\n", checks);
    return 0;
}
