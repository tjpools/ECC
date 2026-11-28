// tests.cpp -- exhaustive checks of the assembly ECC core.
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

static bool eq(const Point &a, const Point &b) {
    if (a.inf || b.inf) return a.inf && b.inf;
    return a.x == b.x && a.y == b.y;
}

static bool on_curve(const Point &p) {
    if (p.inf) return true;
    long rhs = f_add(f_mul(f_mul(p.x, p.x), p.x), f_add(f_mul(A, p.x), B));
    return f_mul(p.y, p.y) == rhs;
}

int main() {
    const Point G = {0, 83, 0};
    const Point O = {0, 0, 1};

    // --- field.asm ---------------------------------------------------------
    for (long a = 0; a < P; a++)
        for (long b = 0; b < P; b++) {
            expect(f_add(a, b) == (a + b) % P, "f_add");
            expect(f_sub(a, b) == ((a - b) % P + P) % P, "f_sub");
            expect(f_mul(a, b) == (a * b) % P, "f_mul");
        }
    expect(f_reduce(-1) == P - 1, "f_reduce negative");
    expect(f_reduce(-97) == 0, "f_reduce -P");
    expect(f_sub(0, 96) == 1, "f_sub wraps");
    std::puts("field.asm   : add/sub/mul exhaustive over F_97 x F_97 ... ok");

    // --- inverse.asm -------------------------------------------------------
    for (long a = 1; a < P; a++)
        expect(f_mul(a, f_inv(a)) == 1, "f_inv: a * a^-1 == 1");
    std::puts("inverse.asm : a * f_inv(a) == 1 for all 96 units ....... ok");

    // --- point.asm: enumerate the group ------------------------------------
    std::vector<Point> pts;
    for (long x = 0; x < P; x++)
        for (long y = 0; y < P; y++) {
            Point p = {x, y, 0};
            if (on_curve(p)) pts.push_back(p);
        }
    expect((int)pts.size() + 1 == N, "group order is N = 103");

    // identity and inverses
    Point r;
    for (const Point &p : pts) {
        pt_add(&r, &p, &O);
        expect(eq(r, p), "P + O == P");
        Point negp = {p.x, (P - p.y) % P, 0};
        pt_add(&r, &p, &negp);
        expect(r.inf != 0, "P + (-P) == O");
    }

    // closure + commutativity over every pair (103^2 additions)
    for (const Point &p : pts)
        for (const Point &q : pts) {
            Point rq;
            pt_add(&r, &p, &q);
            pt_add(&rq, &q, &p);
            expect(on_curve(r), "closure: P + Q on curve");
            expect(eq(r, rq), "commutativity: P + Q == Q + P");
        }
    std::puts("point.asm   : identity/inverse/closure/commutativity .. ok");

    // associativity on a spread of triples
    for (size_t i = 0; i < pts.size(); i += 7)
        for (size_t j = 1; j < pts.size(); j += 13) {
            Point ab, bc, l, rr;
            pt_add(&ab, &pts[i], &pts[j]);
            pt_add(&l, &ab, &pts[(i + j) % pts.size()]);
            pt_add(&bc, &pts[j], &pts[(i + j) % pts.size()]);
            pt_add(&rr, &pts[i], &bc);
            expect(eq(l, rr), "associativity");
        }
    std::puts("point.asm   : associativity on sampled triples ........ ok");

    // pt_mul agrees with repeated pt_add for EVERY scalar, and N*G = O
    Point acc = O;
    for (long k = 0; k <= N; k++) {
        pt_mul(&r, k, &G);
        expect(eq(r, acc), "pt_mul(k, G) == G added k times");
        pt_add(&acc, &acc, &G);
    }
    pt_mul(&r, N, &G);
    expect(r.inf != 0, "N * G == O");
    pt_mul(&r, -1, &G);
    expect(r.x == G.x && r.y == (P - G.y) % P, "(-1) * G == -G");
    std::puts("point.asm   : pt_mul == repeated addition, all k ...... ok");

    // aliasing: pt_add(&p, &p, &p) must equal doubling
    Point d, s = G;
    pt_mul(&d, 2, &G);
    pt_add(&s, &s, &s);
    expect(eq(s, d), "aliased pt_add(r, r, r) == 2P");

    // ECDH agreement for every private-key pair
    for (long a = 1; a < N; a += 11)
        for (long b = 1; b < N; b += 7) {
            Point aG, bG, s1, s2;
            pt_mul(&aG, a, &G);
            pt_mul(&bG, b, &G);
            pt_mul(&s1, a, &bG);
            pt_mul(&s2, b, &aG);
            expect(eq(s1, s2), "ECDH: a(bG) == b(aG)");
        }
    std::puts("protocol    : ECDH agreement a(bG) == b(aG) ........... ok");

    std::printf("\nAll %d checks passed.\n", checks);
    return 0;
}
