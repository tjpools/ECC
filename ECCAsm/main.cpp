// main.cpp -- printing, visualization, and file I/O for the asm field core.
//
//   ./ecc_demo            run everything
//   ./ecc_demo points.csv also export all points to a CSV (file I/O demo)

#include <cstdio>
#include <fstream>
#include <random>
#include <vector>

#include "ecc.h"

// ---------------------------------------------------------------------------
// Visualization: ASCII scatter plot of the curve, y upward, x rightward.
// Note the mirror symmetry about y = 48.5 -- every point (x, y) has a
// partner (x, 97 - y), its additive inverse.
// ---------------------------------------------------------------------------
static void plot(const std::vector<Point> &pts) {
    static char grid[P][P];
    for (auto &row : grid)
        for (auto &c : row) c = '.';
    for (const Point &p : pts) grid[p.y][p.x] = '*';

    std::printf("\n  y^2 ≡ x^3 + %ldx + %ld  (mod %ld)   -- %zu affine points\n\n",
                A, B, P, pts.size());
    for (long y = P - 1; y >= 0; y--) {
        std::printf("%3ld ", y);
        fwrite(grid[y], 1, P, stdout);
        std::putchar('\n');
    }
    std::printf("    ");
    for (long x = 0; x < P; x++) std::putchar('0' + x % 10);
    std::putchar('\n');
}

// ---------------------------------------------------------------------------
// File I/O: dump every point as CSV -- plot it with gnuplot, a spreadsheet...
// ---------------------------------------------------------------------------
static void export_csv(const std::vector<Point> &pts, const char *path) {
    std::ofstream out(path);
    out << "x,y\n";
    for (const Point &p : pts) out << p.x << ',' << p.y << '\n';
    std::printf("\nWrote %zu points to %s\n", pts.size(), path);
}

int main(int argc, char **argv) {
    // Enumerate the curve -- every mod_* call below executes in assembly.
    std::vector<Point> pts;
    for (long x = 0; x < P; x++)
        for (long y = 0; y < P; y++)
            if (Point p{x, y, false}; on_curve(p)) pts.push_back(p);

    plot(pts);
    std::printf("\nTotal: %zu affine + infinity = %ld = N (prime -- every "
                "point generates)\n", pts.size(), N);

    // Walk the cyclic group.
    std::printf("\nWalking k*G for G = (%ld, %ld):\n", G.x, G.y);
    Point acc = O;
    for (long k = 1; k <= N; k++) {
        acc = add(acc, G);
        if (k <= 5 || k >= N - 1) {
            if (acc.inf)
                std::printf("  %3ld * G = O   (identity -- the group is cyclic)\n", k);
            else
                std::printf("  %3ld * G = (%2ld, %2ld)\n", k, acc.x, acc.y);
        } else if (k == 6) {
            std::printf("  ...\n");
        }
    }

    // ECDH key exchange.
    std::printf("\n--- ECDH key exchange ---\n");
    std::random_device rd;
    long a = rd() % (N - 1) + 1;
    long b = rd() % (N - 1) + 1;
    Point aG = mul(a, G), bG = mul(b, G);
    Point s1 = mul(a, bG), s2 = mul(b, aG);
    std::printf("Alice: d = %3ld, public aG = (%2ld, %2ld)\n", a, aG.x, aG.y);
    std::printf("Bob:   d = %3ld, public bG = (%2ld, %2ld)\n", b, bG.x, bG.y);
    std::printf("Shared secret: Alice (%2ld, %2ld)  Bob (%2ld, %2ld)  -> %s\n",
                s1.x, s1.y, s2.x, s2.y, s1 == s2 ? "MATCH" : "MISMATCH!");

    if (argc > 1) export_csv(pts, argv[1]);
    return 0;
}
