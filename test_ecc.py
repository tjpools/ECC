"""Sanity tests for the toy curve. Run: python3 -m unittest -v"""

import unittest

from ecc import P, A, B, N, G, O, add, neg, mul, is_on_curve, all_points, point_order


class TestCurve(unittest.TestCase):
    def test_curve_is_nonsingular(self):
        self.assertNotEqual((4 * A**3 + 27 * B**2) % P, 0)

    def test_generator_on_curve(self):
        self.assertTrue(is_on_curve(G))

    def test_group_order(self):
        self.assertEqual(len(all_points()) + 1, N)

    def test_generator_has_full_order(self):
        self.assertEqual(point_order(G), N)


class TestGroupLaw(unittest.TestCase):
    def test_identity(self):
        self.assertEqual(add(G, O), G)
        self.assertEqual(add(O, G), G)

    def test_inverse(self):
        self.assertIs(add(G, neg(G)), O)

    def test_closure_and_commutativity(self):
        pts = all_points()[:12]
        for p1 in pts:
            for p2 in pts:
                s = add(p1, p2)
                self.assertTrue(is_on_curve(s))
                self.assertEqual(s, add(p2, p1))

    def test_associativity(self):
        pts = all_points()
        p1, p2, p3 = pts[3], pts[40], pts[77]
        self.assertEqual(add(add(p1, p2), p3), add(p1, add(p2, p3)))

    def test_scalar_mul_matches_repeated_addition(self):
        acc = O
        for k in range(N + 2):
            self.assertEqual(mul(k, G), acc)
            acc = add(acc, G)

    def test_n_times_g_is_identity(self):
        self.assertIs(mul(N, G), O)


class TestProtocols(unittest.TestCase):
    def test_ecdh_agreement(self):
        a, b = 17, 59
        self.assertEqual(mul(a, mul(b, G)), mul(b, mul(a, G)))

    def test_ecdsa_roundtrip(self):
        from ecdsa import sign, verify
        priv, pub = 42, mul(42, G)
        sig = sign(priv, b"hello")
        self.assertTrue(verify(pub, b"hello", sig))
        self.assertFalse(verify(pub, b"goodbye", sig))

    def test_discrete_log_attacks(self):
        from crack import brute_force, bsgs
        for d in (1, 2, 50, N - 1):
            Q = mul(d, G)
            self.assertEqual(brute_force(Q)[0], d)
            self.assertEqual(bsgs(Q)[0], d)


if __name__ == "__main__":
    unittest.main()
