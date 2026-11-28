// main.cpp -- demo driver for the assembly ECC core.
//
// All the math lives in field.asm / inverse.asm / point.asm; this file
// just calls it: enumerates the curve, walks the cyclic group, and runs
// a toy ECDH key exchange.

#include <cstdio>
#include <random>

#include "ecc.h"

static const Point G = {0, 83, 0};   // generator: 83^2 = 2 = 0^3 + 3*0 + 2 (mod 97)

int main() {
    std::printf("Curve: y^2 = x^3 + %dx + %d  (mod %d)   [asm core]\n\n", A, B, P);

    // --- Enumerate the curve using f_mul/f_add from field.asm ------------
    int count = 0;
    for (long x = 0; x < P; x++) {
        long rhs = f_add(f_mul(f_mul(x, x), x), f_add(f_mul(A, x), B));
        for (long y = 0; y < P; y++)
            if (f_mul(y, y) == rhs) count++;
    }
    std::printf("Affine points: %d  (+ infinity = %d = N, prime)\n\n", count, count + 1);

    // --- Walk the group with pt_add from point.asm ------------------------
    std::printf("Walking k*G for G = (%ld, %ld):\n", G.x, G.y);
    Point acc = {0, 0, 1};               // start at O
    for (long k = 1; k <= N; k++) {
        pt_add(&acc, &acc, &G);
        if (k <= 5 || k >= N - 1) {
            if (acc.inf)
                std::printf("  %3ld * G = O   (identity -- the group is cyclic)\n", k);
            else
                std::printf("  %3ld * G = (%2ld, %2ld)\n", k, acc.x, acc.y);
        } else if (k == 6) {
            std::printf("  ...\n");
        }
    }

    // --- ECDH with pt_mul --------------------------------------------------
    std::printf("\n--- ECDH key exchange ---\n");
    std::random_device rd;
    long a = rd() % (N - 1) + 1;
    long b = rd() % (N - 1) + 1;

    Point A_pub, B_pub, s1, s2;
    pt_mul(&A_pub, a, &G);               // Alice sends aG
    pt_mul(&B_pub, b, &G);               // Bob sends bG
    pt_mul(&s1, a, &B_pub);              // Alice: a(bG)
    pt_mul(&s2, b, &A_pub);              // Bob:   b(aG)

    std::printf("Alice: d = %3ld, public aG = (%2ld, %2ld)\n", a, A_pub.x, A_pub.y);
    std::printf("Bob:   d = %3ld, public bG = (%2ld, %2ld)\n", b, B_pub.x, B_pub.y);
    std::printf("Shared secret: Alice (%2ld, %2ld)  Bob (%2ld, %2ld)  -> %s\n",
                s1.x, s1.y, s2.x, s2.y,
                (s1.x == s2.x && s1.y == s2.y && s1.inf == s2.inf) ? "MATCH" : "MISMATCH!");
    return 0;
}
