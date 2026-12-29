/* numbers of two long doubles: hi holds the value rounded, lo holds the rest.
 * that is twice the digits of long double, 128 bits on x86_64 and 226 on arm64.
 *
 * the formulas are those of T. J. Dekker, "A Floating-Point Technique for Extending the
 * Available Precision" (1971), and of D. Knuth, "The Art of Computer Programming", 4.2.2 */
#ifndef WIDE_H
#define WIDE_H

#include <float.h>
#include <math.h>

typedef struct {
	long double hi, lo;
} wide;

/* the last bit of a wide number whose value is near 1 */
#define WIDE_EPSILON (LDBL_EPSILON * LDBL_EPSILON)

static inline wide widen(long double x)
{
	wide r = {x, 0};
	return r;
}

/* a + b, exact, where |a| >= |b| or a is 0 */
static inline wide join(long double a, long double b)
{
	wide r;
	r.hi = a + b;
	r.lo = b - (r.hi - a);
	return r;
}

/* a + b, exact */
static inline wide sum2(long double a, long double b)
{
	wide r;
	r.hi = a + b;
	long double t = r.hi - a;
	r.lo = (a - (r.hi - t)) + (b - t);
	return r;
}

/* a * b, exact. each factor splits into two halves whose products fit */
static inline wide prod2(long double a, long double b)
{
	const long double c = (1ULL << ((LDBL_MANT_DIG + 1) / 2)) + 1;
	long double ca = c * a, cb = c * b;
	long double ah = ca - (ca - a), al = a - ah;
	long double bh = cb - (cb - b), bl = b - bh;
	wide r;
	r.hi = a * b;
	r.lo = ((ah * bh - r.hi) + ah * bl + al * bh) + al * bl;
	return r;
}

static inline wide neg(wide a)
{
	a.hi = -a.hi;
	a.lo = -a.lo;
	return a;
}

/* a * 2^k */
static inline wide shift(wide a, int k)
{
	a.hi = scalbnl(a.hi, k);
	a.lo = scalbnl(a.lo, k);
	return a;
}

static inline wide add(wide a, wide b)
{
	wide s = sum2(a.hi, b.hi), t = sum2(a.lo, b.lo);
	s = join(s.hi, s.lo + t.hi);
	return join(s.hi, s.lo + t.lo);
}

static inline wide mul(wide a, wide b)
{
	wide p = prod2(a.hi, b.hi);
	return join(p.hi, p.lo + (a.hi * b.lo + a.lo * b.hi));
}

static inline wide div(wide a, wide b)
{
	/* long division with three digits of one long double each */
	long double q1 = a.hi / b.hi;
	wide r = add(a, neg(mul(b, widen(q1))));
	long double q2 = r.hi / b.hi;
	r = add(r, neg(mul(b, widen(q2))));
	return add(join(q1, q2), widen(r.hi / b.hi));
}

static inline wide root(wide a)
{
	/* one step of Newton doubles the digits */
	long double x = sqrtl(a.hi);
	if (x == 0)
		return widen(x);
	return join(x, add(a, neg(prod2(x, x))).hi / (2 * x));
}

/* the sum of n numbers that may cancel. t is overwritten */
static inline wide sum(long double *t, int n)
{
	/* each pass moves what a sum drops one place down, and loses nothing */
	for (int pass = 1; pass < n; pass++)
		for (int i = n - 1; i > 0; i--) {
			wide s = sum2(t[i - 1], t[i]);
			t[i - 1] = s.hi;
			t[i] = s.lo;
		}
	wide r = widen(0);
	for (int i = n - 1; i >= 0; i--)
		r = add(widen(t[i]), r);
	return r;
}

/* digits of a constant, in doubles that add up to it */
static const double PI[5] = {0x1.921fb54442d18p+1, 0x1.1a62633145c07p-53, -0x1.f1976b7ed8fbcp-109, 0x1.4cf98e804177dp-163, 0x1.31d89cd9128a5p-217};
static const double LN2[5] = {0x1.62e42fefa39efp-1, 0x1.abc9e3b39803fp-56, 0x1.7b57a079a1934p-111, -0x1.ace93a4ebe5d1p-165, -0x1.23a2a82ea0c24p-219};
static const double LN10[5] = {0x1.26bb1bbb55516p+1, -0x1.f48ad494ea3e9p-53, -0x1.9ebae3ae0260cp-107, -0x1.2d10378be1cf1p-161, 0x1.0403e05ae52c6p-215};
/* the constant of Euler, and the zeta function at 3 */
static const double EULER[5] = {0x1.2788cfc6fb619p-1, -0x1.6cb90701fbfabp-58, -0x1.34a95e3133c51p-112, 0x1.9730064300f7dp-166, -0x1.71eca0084e369p-221};
static const double ZETA3[5] = {0x1.33ba004f00621p+0, 0x1.c1b8b8ae2cf35p-55, -0x1.f01c9cfe9049dp-109, -0x1.6d97f445d6c71p-165, 0x1.5896bfb5c6827p-219};

static inline wide constant(const double digits[5])
{
	wide r = widen(digits[4]);
	for (int i = 3; i >= 0; i--)
		r = add(widen(digits[i]), r);
	return r;
}

#endif
