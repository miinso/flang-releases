/* math functions of long double for the constants that flang computes.
 *
 * flang computes a constant with the C library that it is linked with. musl computes
 * these functions in double: the real ones where long double has 113 bits (arm64), the
 * complex ones everywhere. this file has all of them with the digits of the type.
 *
 * speed does not matter here, so each function is a textbook series in numbers of twice
 * the digits (wide.h). no table and no code comes from another math library */
#include <complex.h>
#include <fenv.h>

#include "wide.h"

/* a term this much smaller than its sum no longer counts */
#define SMALL (WIDE_EPSILON / 8)

/* beyond this, exp and all that grows like it is out of range */
#define FAR 20000

/* a result that does not exist, and an infinite one. a compiler that computes 0 / 0 by itself
 * leaves the flags alone, so both raise theirs by hand */
static long double undefined(void)
{
	feraiseexcept(FE_INVALID);
	return NAN;
}

static long double pole(long double sign)
{
	feraiseexcept(FE_DIVBYZERO);
	return copysignl(INFINITY, sign);
}

/* a * 2^k, rounded to long double */
static long double narrow(wide a, int k)
{
	return scalbnl(a.hi, k);
}

/* e^x - 1 by the series of Taylor, for |x| < 1 */
static wide expm1_series(wide x)
{
	wide term = x, all = x;
	for (int n = 2; fabsl(term.hi) > SMALL * fabsl(all.hi); n++) {
		term = div(mul(term, x), widen(n));
		all = add(all, term);
	}
	return all;
}

/* e^x = m * 2^k, m near 1. returns m. |x| <= FAR */
static wide exp_wide(wide x, int *k)
{
	wide ln2 = constant(LN2);
	*k = lrintl(x.hi / ln2.hi);
	return add(expm1_series(add(x, neg(mul(ln2, widen(*k))))), widen(1));
}

static long double raw_expl(long double x)
{
	int k;
	if (isnan(x))
		return x;
	/* the result overflows or underflows, and says so in the flags */
	if (fabsl(x) > FAR)
		return isinf(x) ? (x > 0 ? x : 0) : scalbnl(1, x > 0 ? FAR : -FAR * 2);
	wide m = exp_wide(widen(x), &k);
	return narrow(m, k);
}

static long double raw_expm1l(long double x)
{
	int k;
	if (isnan(x) || x == 0)
		return x;
	if (x > FAR)
		return raw_expl(x);
	if (x < -LDBL_MANT_DIG)
		return -1;
	if (fabsl(x) < 0.5L)
		return expm1_series(widen(x)).hi;
	wide m = exp_wide(widen(x), &k);
	/* the 1 no longer counts far out, and m * 2^k can be past the largest number */
	return k > 2 * LDBL_MANT_DIG ? narrow(m, k) : add(shift(m, k), widen(-1)).hi;
}

/* log((1 + s) / (1 - s)) = 2 (s + s^3/3 + s^5/5 + ...), for |s| < 1/5 */
static wide log_series(wide s)
{
	wide square = mul(s, s), power = s, all = s;
	for (int n = 3; fabsl(power.hi) > SMALL * fabsl(all.hi); n += 2) {
		power = mul(power, square);
		all = add(all, div(power, widen(n)));
	}
	return shift(all, 1);
}

/* x = m * 2^k with m between sqrt(1/2) and sqrt(2). returns log(m), exact 0 for a power of 2.
 * x > 0 */
static wide log_split(wide x, int *k)
{
	long double m = frexpl(x.hi, k);
	if (m < 0.70710678L)
		--*k;
	x = shift(x, -*k);
	return log_series(div(add(x, widen(-1)), add(x, widen(1))));
}

static wide log_wide(wide x)
{
	int k;
	wide m = log_split(x, &k);
	return add(mul(constant(LN2), widen(k)), m);
}

/* log(1 + x) without the sum, which would drop the digits of a small x */
static wide log1p_wide(wide x)
{
	if (fabsl(x.hi) < 0.25L)
		return log_series(div(x, add(x, widen(2))));
	return log_wide(add(x, widen(1)));
}

/* what the log of a number has no digits for: nan, infinity, 0 and below */
static int log_edge(long double *x)
{
	/* to compare a nan raises a flag */
	if (isnan(*x))
		return 1;
	if (*x > 0 && !isinf(*x))
		return 0;
	if (*x == 0)
		*x = pole(-1);
	else if (*x < 0)
		*x = undefined();
	return 1;
}

static long double raw_logl(long double x)
{
	return log_edge(&x) ? x : log_wide(widen(x)).hi;
}

static long double raw_log2l(long double x)
{
	int k;
	if (log_edge(&x))
		return x;
	wide m = log_split(widen(x), &k);
	return add(widen(k), div(m, constant(LN2))).hi;
}

static long double raw_log10l(long double x)
{
	return log_edge(&x) ? x : div(log_wide(widen(x)), constant(LN10)).hi;
}

static long double raw_log1pl(long double x)
{
	long double y = 1 + x;
	if (isnan(x) || x == 0)
		return x;
	if (x <= -1 || isinf(x))
		return log_edge(&y), y;
	return log1p_wide(widen(x)).hi;
}

static long double raw_powl(long double x, long double y)
{
	if (y == 0 || x == 1)
		return 1;
	if (isnan(x) || isnan(y))
		return x + y;
	long double size = fabsl(x);
	int whole = isinf(y) || y == rintl(y);
	/* a large y is even: its last bit stands for more than 1 */
	long double sign = signbit(x) && whole && !isinf(y) && fmodl(y, 2) != 0 ? -1 : 1;
	if (isinf(y))
		return size == 1 ? 1 : (size > 1) == (y > 0) ? INFINITY : 0;
	if (size == 0 || isinf(size))
		return (size == 0) == (y > 0) ? sign * 0 : size == 0 ? pole(sign) : sign * size;
	if (x < 0 && !whole)
		return undefined();
	wide l = log_wide(widen(size));
	long double about = l.hi * y;
	if (fabsl(about) > FAR)
		return sign * raw_expl(about);
	if (fabsl(about) < LDBL_EPSILON / 8)
		return sign;
	int k;
	wide m = exp_wide(mul(l, widen(y)), &k);
	return sign * narrow(m, k);
}

/* sinh and cosh of x >= 0, both over the same 2^k. x <= FAR */
static void sinh_cosh(long double x, wide *s, wide *c, int *k)
{
	if (x < 0.5L) {
		/* with p = e^x - 1 and q = 1 - e^-x: sinh = (p + q) / 2 and cosh = 1 + p q / 2 */
		wide p = expm1_series(widen(x)), q = div(p, add(p, widen(1)));
		*s = shift(add(p, q), -1);
		*c = add(widen(1), shift(mul(p, q), -1));
		*k = 0;
		return;
	}
	wide up = exp_wide(widen(x), k), down = widen(0);
	if (*k < 2 * LDBL_MANT_DIG)
		down = shift(div(widen(1), up), -2 * *k);
	*s = add(up, neg(down));
	*c = add(up, down);
	--*k;
}

static long double raw_sinhl(long double x)
{
	int k;
	wide s, c;
	if (x == 0 || isnan(x))
		return x;
	if (fabsl(x) > FAR)
		return x > 0 ? raw_expl(x) : -raw_expl(-x);
	sinh_cosh(fabsl(x), &s, &c, &k);
	return copysignl(narrow(s, k), x);
}

static long double raw_coshl(long double x)
{
	int k;
	wide s, c;
	if (isnan(x) || fabsl(x) > FAR)
		return raw_expl(fabsl(x));
	sinh_cosh(fabsl(x), &s, &c, &k);
	return narrow(c, k);
}

static long double raw_tanhl(long double x)
{
	int k;
	wide s, c;
	if (x == 0 || isnan(x))
		return x;
	if (fabsl(x) > LDBL_MANT_DIG)
		return copysignl(1, x);
	sinh_cosh(fabsl(x), &s, &c, &k);
	return copysignl(div(s, c).hi, x);
}

/* from here on x^2 + 1 is x^2, and log(2 x) takes the place of asinh and acosh */
#define SQUARE_FAR (1 / WIDE_EPSILON)

static wide log_twice(wide x)
{
	return add(log_wide(x), constant(LN2));
}

/* log(x + sqrt(x^2 + 1)) as the log1p of a sum without a difference. x >= 0 */
static wide asinh_wide(wide x)
{
	if (x.hi > SQUARE_FAR)
		return log_twice(x);
	wide square = mul(x, x), one = widen(1);
	return log1p_wide(add(x, div(square, add(one, root(add(one, square))))));
}

static long double raw_asinhl(long double x)
{
	if (x == 0 || isnan(x) || isinf(x))
		return x;
	return copysignl(asinh_wide(widen(fabsl(x))).hi, x);
}

static long double raw_acoshl(long double x)
{
	if (isnan(x) || (isinf(x) && x > 0))
		return x;
	if (x < 1)
		return undefined();
	if (x > SQUARE_FAR)
		return log_twice(widen(x)).hi;
	/* with t = x - 1: log1p(t + sqrt(t (t + 2))) */
	wide t = sum2(x, -1);
	return log1p_wide(add(t, root(mul(t, add(t, widen(2)))))).hi;
}

/* erf(x) = 2 x e^(-x^2) / sqrt(pi) (1 + 2x^2/3 + (2x^2)^2/(3 5) + ...). each term is positive */
static wide erf_series(long double x)
{
	int k;
	wide square = prod2(x, x), twice = shift(square, 1), term = widen(1), all = term;
	for (int n = 3; term.hi > SMALL * all.hi; n += 2) {
		term = div(mul(term, twice), widen(n));
		all = add(all, term);
	}
	wide e = exp_wide(neg(square), &k);
	return mul(div(widen(2 * x), root(constant(PI))), shift(mul(all, e), k));
}

/* the x from where erfc needs a fraction of its own: 1 - erf loses as many digits as erfc is small */
#define ERFC_FAR 5.5L

static long double raw_erfl(long double x)
{
	if (x == 0 || isnan(x))
		return x;
	/* the square of a small x underflows, and no longer counts */
	if (fabsl(x) < LDBL_EPSILON / 8)
		return mul(widen(x), div(widen(2), root(constant(PI)))).hi;
	return fabsl(x) > 10 ? copysignl(1, x) : erf_series(x).hi;
}

static long double raw_erfcl(long double x)
{
	int k;
	if (isnan(x))
		return x;
	if (fabsl(x) < LDBL_EPSILON / 8)
		return 1;
	if (x < -10)
		return 2;
	if (x < ERFC_FAR)
		return add(widen(1), neg(erf_series(x))).hi;
	if (x > 200)
		return isinf(x) ? 0 : raw_expl(-x * 100);
	/* e^(-x^2) / sqrt(pi) / (x + (1/2) / (x + (2/2) / (x + (3/2) / (x + ...)))) */
	wide tail = widen(x);
	for (int n = 50; n > 0; n--)
		tail = add(widen(x), div(widen(n / 2.0L), tail));
	wide e = exp_wide(neg(prod2(x, x)), &k);
	return narrow(div(e, mul(root(constant(PI)), tail)), k);
}

/* sine of an x of at most 2, by the series of Taylor */
static wide sin_series(wide x)
{
	wide square = neg(mul(x, x)), term = x, all = x;
	for (int n = 2; fabsl(term.hi) > SMALL * fabsl(all.hi); n += 2) {
		term = div(mul(term, square), widen(n * (n + 1)));
		all = add(all, term);
	}
	return all;
}

/* the series of Stirling: log(gamma(x)) = (x - 1/2) log(x) - x + log(2 pi)/2 + the sum over n of
 * B(2n) / (2n (2n - 1) x^(2n - 1)). from x = 32 on, 25 terms leave an error of 2^-170.
 * the Bernoulli numbers B come from the tangent numbers, whole numbers that need sums alone:
 * R. Brent and D. Harvey, "Fast computation of Bernoulli, Tangent and Secant numbers" (2011) */
static wide stirling(wide x)
{
	enum { N = 25 };
	wide t[N + 1], power = div(widen(1), x), square = mul(power, power), l = log_wide(x), half = widen(0.5L);
	t[1] = widen(1);
	for (int n = 2; n <= N; n++)
		t[n] = mul(t[n - 1], widen(n - 1));
	for (int n = 2; n <= N; n++)
		for (int m = n; m <= N; m++)
			t[m] = add(mul(t[m - 1], widen(m - n)), mul(t[m], widen(m - n + 2)));
	wide all = shift(log_wide(shift(constant(PI), 1)), -1);
	for (int n = 1; n <= N; n++) {
		/* B(2n) / (2n) = -(-1)^n t(n) / (4^n (4^n - 1)) */
		wide four = widen(scalbnl(1, 2 * n));
		wide term = div(mul(t[n], power), mul(mul(four, add(four, widen(-1))), widen(2 * n - 1)));
		all = add(all, n % 2 ? term : neg(term));
		power = mul(power, square);
	}
	return add(add(mul(add(x, neg(half)), l), neg(x)), all);
}

/* gamma(x) = e^returned / *below, for x >= 1/2: gamma(x) = gamma(x + n) / (x (x + 1) ... (x + n - 1)) */
static wide gamma_log(wide x, wide *below)
{
	*below = widen(1);
	for (; x.hi < 32; x = add(x, widen(1)))
		*below = mul(*below, x);
	return stirling(x);
}

/* sin(pi x) / pi for an x that is not whole */
static wide sin_pi(long double x)
{
	long double n = roundl(x);
	wide s = div(sin_series(mul(widen(x - n), constant(PI))), constant(PI));
	return fmodl(n, 2) != 0 ? neg(s) : s;
}

static long double raw_tgammal(long double x)
{
	int k;
	wide below;
	if (isnan(x) || (isinf(x) && x > 0))
		return x;
	if (x == 0)
		return pole(x);
	/* next to 0 it is 1 / x */
	if (fabsl(x) < LDBL_EPSILON / 8)
		return 1 / x;
	if (x < 0 && x == rintl(x))
		return undefined();
	if (fabsl(x) > 2000)
		return x > 0 ? raw_expl(FAR) : raw_expl(-FAR);
	if (x >= 0.5L) {
		wide m = exp_wide(gamma_log(widen(x), &below), &k);
		return narrow(div(m, below), k);
	}
	/* gamma(x) gamma(1 - x) = pi / sin(pi x) */
	wide m = exp_wide(neg(gamma_log(sum2(1, -x), &below)), &k);
	return narrow(div(mul(m, below), sin_pi(x)), k);
}

/* log(gamma(1 + x)) for |x| < 2^-38, where the way over log would lose digits */
static wide lgamma_series(long double x)
{
	wide pi = constant(PI), square = mul(pi, pi), y = widen(x), all;
	/* the sum of zeta(n) (-x)^n / n. zeta(2) = pi^2 / 6, zeta(4) = pi^4 / 90 */
	all = mul(y, div(mul(square, square), widen(360)));
	all = mul(y, add(all, neg(div(constant(ZETA3), widen(3)))));
	all = mul(y, add(all, div(square, widen(12))));
	return mul(y, add(all, neg(constant(EULER))));
}

static long double raw_lgammal_r(long double x, int *sign)
{
	int k;
	wide below, l;
	*sign = 1;
	if (isnan(x))
		return x;
	if (isinf(x))
		return INFINITY;
	if (x < 0 ? x != rintl(x) && fmodl(floorl(x), 2) != 0 : signbit(x))
		*sign = -1;
	if (x <= 0 && x == rintl(x))
		return pole(1);
	if (fabsl(x) < LDBL_EPSILON / 8)
		return -raw_logl(fabsl(x));
	if (fabsl(x - 1) < 0x1p-38L)
		return lgamma_series(x - 1).hi;
	if (fabsl(x - 2) < 0x1p-38L)
		return add(lgamma_series(x - 2), log1p_wide(widen(x - 2))).hi;
	if (x > SQUARE_FAR) {
		/* x (log(x) - 1), and the rest no longer counts */
		long double m = frexpl(x, &k);
		return narrow(mul(widen(m), add(log_wide(widen(x)), widen(-1))), k);
	}
	if (x >= 0.5L) {
		l = gamma_log(widen(x), &below);
		return add(l, neg(log_wide(below))).hi;
	}
	l = gamma_log(sum2(1, -x), &below);
	wide s = sin_pi(x);
	return add(log_wide(div(below, s.hi < 0 ? neg(s) : s)), neg(l)).hi;
}

/* ---- complex functions. x is the real part, y the imaginary one ---- */

/* sine and cosine of x */
static void sin_cos(wide x, wide *s, wide *c)
{
	/* so far out a wide number has no digits left behind the point */
	if (fabsl(x.hi) > 1 / LDBL_EPSILON) {
		*s = widen(sinl(x.hi));
		*c = widen(cosl(x.hi));
		return;
	}
	/* x - n pi/2 next to a multiple of pi/2 needs more digits of pi than a wide number has */
	long double n = rintl(x.hi / constant(PI).hi * 2), t[12] = {x.hi, x.lo};
	for (int i = 0; i < 5; i++) {
		wide p = prod2(-n / 2, PI[i]);
		t[2 * i + 2] = p.hi;
		t[2 * i + 3] = p.lo;
	}
	wide r = sum(t, 12), sine = sin_series(r), half = sin_series(shift(r, -1));
	wide cosine = add(widen(1), neg(shift(mul(half, half), 1)));
	int quarter = (int)fmodl(n, 4) & 3;
	*s = quarter & 1 ? cosine : sine;
	*c = quarter & 1 ? sine : cosine;
	if (quarter & 2)
		*s = neg(*s);
	if (quarter == 1 || quarter == 2)
		*c = neg(*c);
}

/* the angle of x + iy. one step of Newton on the angle that musl gives */
static wide angle(wide y, wide x)
{
	wide s, c, a = widen(atan2l(y.hi, x.hi));
	if (y.hi == 0 && x.hi >= 0)
		return a;
	/* only the direction matters. so far apart, the smaller part no longer counts */
	int k = -ilogbl(fmaxl(fabsl(x.hi), fabsl(y.hi)));
	x = shift(x, k);
	y = shift(y, k);
	sin_cos(a, &s, &c);
	return add(a, div(add(mul(y, c), neg(mul(x, s))), add(mul(x, c), mul(y, s))));
}

/* log(sqrt(x^2 + y^2)), not both 0 */
static wide log_abs(long double x, long double y)
{
	int k;
	long double big = fmaxl(fabsl(x), fabsl(y)), small = fminl(fabsl(x), fabsl(y));
	if (big >= 0.5L && big < 2) {
		/* next to the unit circle the log is as small as x^2 + y^2 - 1 */
		wide b = prod2(big, big), s = prod2(small, small);
		long double t[] = {b.hi, -1, b.lo, s.hi, s.lo};
		return shift(log1p_wide(sum(t, 5)), -1);
	}
	frexpl(big, &k);
	big = scalbnl(big, -k);
	small = scalbnl(small, -k);
	wide l = shift(log_wide(add(prod2(big, big), prod2(small, small))), -1);
	return add(l, mul(widen(k), constant(LN2)));
}

/* the square root of x + iy, with a real part >= 0 */
static void sqrt_wide(wide x, wide y, wide *re, wide *im)
{
	long double size = fmaxl(fabsl(x.hi), fabsl(y.hi));
	if (size == 0) {
		*re = widen(0);
		*im = y;
		return;
	}
	/* an even power of 2 keeps the squares in range */
	int k = ilogbl(size) / 2;
	x = shift(x, -2 * k);
	y = shift(y, -2 * k);
	/* the part that comes from a sum, and the other one from x + iy = root^2 */
	wide length = root(add(mul(x, x), mul(y, y)));
	wide a = root(shift(add(length, x.hi < 0 ? neg(x) : x), -1));
	wide b = div(shift(y, -1), a);
	if (x.hi < 0) {
		wide t = a;
		a = signbit(y.hi) ? neg(b) : b;
		b = signbit(y.hi) ? neg(t) : t;
	}
	*re = shift(a, k);
	*im = shift(b, k);
}

/* e^x (cos(y) + i sin(y)), for finite numbers */
static long double complex exp_turn(wide x, wide y)
{
	int k;
	wide s, c, m = exp_wide(fabsl(x.hi) > FAR ? widen(copysignl(FAR, x.hi)) : x, &k);
	sin_cos(y, &s, &c);
	return CMPLXL(narrow(mul(m, c), k), narrow(mul(m, s), k));
}

/* the sine or cosine of an infinity does not exist. a nan just stays one */
static long double no_angle(long double y)
{
	return isnan(y) ? y : undefined();
}

static long double complex raw_cexpl(long double complex z)
{
	long double x = creall(z), y = cimagl(z);
	if (y == 0)
		return CMPLXL(raw_expl(x), y);
	if (!isfinite(y))
		return !isinf(x) ? CMPLXL(no_angle(y), no_angle(y)) : x < 0 ? CMPLXL(0, copysignl(0, y)) : CMPLXL(x, no_angle(y));
	if (!isfinite(x))
		return CMPLXL(raw_expl(x) * cosl(y), raw_expl(x) * sinl(y));
	return exp_turn(widen(x), widen(y));
}

static long double complex raw_clogl(long double complex z)
{
	long double x = creall(z), y = cimagl(z);
	if (isinf(x) || isinf(y))
		return CMPLXL(INFINITY, atan2l(y, x));
	if (isnan(x) || isnan(y))
		return CMPLXL(x + y, x + y);
	if (x == 0 && y == 0)
		return CMPLXL(pole(-1), atan2l(y, x));
	return CMPLXL(log_abs(x, y).hi, angle(widen(y), widen(x)).hi);
}

static long double complex raw_csqrtl(long double complex z)
{
	long double x = creall(z), y = cimagl(z);
	wide re, im;
	if (isinf(y))
		return CMPLXL(INFINITY, y);
	if (isinf(x))
		return x > 0 ? CMPLXL(x, isnan(y) ? y : copysignl(0, y)) : CMPLXL(isnan(y) ? y : 0, copysignl(x, y));
	if (isnan(x) || isnan(y))
		return CMPLXL(x + y, x + y);
	sqrt_wide(widen(x), widen(y), &re, &im);
	/* the sign of an exact 0 is lost on the way */
	return CMPLXL(fabsl(re.hi), copysignl(im.hi, y));
}

/* sinh(x + iy) = sinh(x) cos(y) + i cosh(x) sin(y) */
static long double complex raw_csinhl(long double complex z)
{
	int k;
	long double x = creall(z), y = cimagl(z), size = fminl(fabsl(x), FAR);
	wide sh, ch, s, c;
	if (y == 0)
		return CMPLXL(raw_sinhl(x), y);
	if (!isfinite(y))
		return CMPLXL(x == 0 || isinf(x) ? x : no_angle(y), no_angle(y));
	/* cos(y) and sin(y) give the sign alone */
	if (isinf(x))
		return CMPLXL(x * cosl(y), fabsl(x) * sinl(y));
	if (isnan(x))
		return CMPLXL(x, x);
	sin_cos(widen(y), &s, &c);
	if (x == 0)
		return CMPLXL(x * c.hi, s.hi);
	sinh_cosh(size, &sh, &ch, &k);
	return CMPLXL(copysignl(1, x) * narrow(mul(sh, c), k), narrow(mul(ch, s), k));
}

/* cosh(x + iy) = cosh(x) cos(y) + i sinh(x) sin(y) */
static long double complex raw_ccoshl(long double complex z)
{
	int k;
	long double x = creall(z), y = cimagl(z), size = fminl(fabsl(x), FAR);
	wide sh, ch, s, c;
	if (y == 0)
		return CMPLXL(raw_coshl(x), isnan(x) ? y : copysignl(1, x) * y);
	if (!isfinite(y))
		return CMPLXL(isinf(x) ? INFINITY : no_angle(y), x == 0 ? 0 : no_angle(y));
	if (isinf(x))
		return CMPLXL(fabsl(x) * cosl(y), x * sinl(y));
	if (isnan(x))
		return CMPLXL(x, x);
	sin_cos(widen(y), &s, &c);
	if (x == 0)
		return CMPLXL(c.hi, x * s.hi);
	sinh_cosh(size, &sh, &ch, &k);
	return CMPLXL(narrow(mul(ch, c), k), copysignl(1, x) * narrow(mul(sh, s), k));
}

/* tanh(x + iy) = (sinh(x) cosh(x) + i sin(y) cos(y)) / (sinh(x)^2 + cos(y)^2) */
static long double complex raw_ctanhl(long double complex z)
{
	int k;
	long double x = creall(z), y = cimagl(z);
	wide sh, ch, s, c;
	if (y == 0)
		return CMPLXL(raw_tanhl(x), y);
	if (isinf(x))
		return CMPLXL(copysignl(1, x), copysignl(0, isfinite(y) ? sinl(y) * cosl(y) : y));
	if (!isfinite(y))
		return CMPLXL(x == 0 ? x : no_angle(y), no_angle(y));
	if (isnan(x))
		return CMPLXL(x, x);
	sin_cos(widen(y), &s, &c);
	if (fabsl(x) > LDBL_MANT_DIG) {
		/* the real part is 1, and the other one 4 sin(y) cos(y) e^(-2 |x|) */
		wide m = exp_wide(widen(-2 * fminl(fabsl(x), FAR / 2)), &k);
		return CMPLXL(copysignl(1, x), narrow(mul(m, mul(s, c)), k + 2));
	}
	sinh_cosh(fabsl(x), &sh, &ch, &k);
	sh = shift(sh, k);
	ch = shift(ch, k);
	wide below = add(mul(sh, sh), mul(c, c));
	return CMPLXL(copysignl(div(mul(sh, ch), below).hi, x), div(mul(s, c), below).hi);
}

/* atan(x + iy) = angle(2x, 1 - x^2 - y^2) / 2 + i/4 log((x^2 + (1 + y)^2) / (x^2 + (1 - y)^2)) */
static long double complex raw_catanl(long double complex z)
{
	long double x = creall(z), y = cimagl(z), size = fabsl(y), re, im;
	wide half_pi = shift(constant(PI), -1);
	if (isinf(x) || isinf(y))
		return CMPLXL(isnan(x) ? x : copysignl(half_pi.hi, x), copysignl(0, y));
	if (isnan(x) || isnan(y))
		return CMPLXL(x + y, y == 0 ? y : x + y);
	if (fmaxl(fabsl(x), size) > SQUARE_FAR) {
		/* pi/2 - 1/z */
		int k = ilogbl(fmaxl(fabsl(x), size));
		x = scalbnl(x, -k);
		size = scalbnl(size, -k);
		im = narrow(div(widen(size), add(prod2(x, x), prod2(size, size))), -k);
		return CMPLXL(copysignl(half_pi.hi, x), copysignl(im, y));
	}
	wide near = sum2(1, -size), square = prod2(x, x), below = add(square, mul(near, near));
	wide right = add(mul(near, sum2(1, size)), neg(square));
	re = shift(angle(widen(2 * x), right), -1).hi;
	if (size == 1 && fabsl(x) < LDBL_EPSILON)
		/* x^2 can underflow here: log(2 / |x|) / 2 */
		im = x == 0 ? pole(1) : shift(add(constant(LN2), neg(log_wide(widen(fabsl(x))))), -1).hi;
	else
		im = shift(log1p_wide(div(widen(4 * size), below)), -2).hi;
	return CMPLXL(re, copysignl(im, y));
}

/* the roots of 1 - z and 1 + z. asin and acos stand on them, by the formulas of W. Kahan,
 * "Branch Cuts for Complex Elementary Functions" (1987) */
static void two_roots(long double x, long double y, wide a[2], wide b[2])
{
	sqrt_wide(sum2(1, -x), widen(-y), &a[0], &a[1]);
	sqrt_wide(sum2(1, x), widen(y), &b[0], &b[1]);
}

/* asinh of the size of x, with a given sign: that of an exact 0 is lost on the way */
static long double asinh_signed(wide x, long double sign)
{
	return copysignl(asinh_wide(x.hi < 0 ? neg(x) : x).hi, sign);
}

static long double complex raw_casinl(long double complex z)
{
	long double x = creall(z), y = cimagl(z);
	wide a[2], b[2];
	if (isinf(x) || isinf(y))
		return CMPLXL(atan2l(x, fabsl(y)), copysignl(INFINITY, y));
	if (isnan(x) || isnan(y))
		return CMPLXL(x == 0 ? x : x + y, x + y);
	two_roots(x, y, a, b);
	return CMPLXL(angle(widen(x), add(mul(a[0], b[0]), neg(mul(a[1], b[1])))).hi,
	              asinh_signed(add(mul(a[0], b[1]), neg(mul(a[1], b[0]))), y));
}

static long double complex raw_cacosl(long double complex z)
{
	long double x = creall(z), y = cimagl(z);
	wide a[2], b[2];
	if (isinf(x) || isinf(y))
		return CMPLXL(atan2l(fabsl(y), x), -copysignl(INFINITY, y));
	if (isnan(x) || isnan(y))
		return CMPLXL(x == 0 ? shift(constant(PI), -1).hi : x + y, x + y);
	two_roots(x, y, a, b);
	return CMPLXL(fabsl(shift(angle(a[0], b[0]), 1).hi), asinh_signed(add(mul(b[0], a[1]), neg(mul(b[1], a[0]))), -y));
}

/* z^w = e^(w log(z)) */
static long double complex raw_cpowl(long double complex z, long double complex w)
{
	long double x = creall(z), y = cimagl(z), u = creall(w), v = cimagl(w);
	if (u == 0 && v == 0)
		return 1;
	if (x == 0 && y == 0 && u > 0)
		return 0;
	if ((x == 0 && y == 0) || !isfinite(x) || !isfinite(y) || !isfinite(u) || !isfinite(v))
		return raw_cexpl(w * raw_clogl(z));
	wide l = log_abs(x, y), a = angle(widen(y), widen(x));
	return exp_turn(add(mul(widen(u), l), neg(mul(widen(v), a))), add(mul(widen(u), a), mul(widen(v), l)));
}

/* ---- the names that flang calls ---- */

/* flang turns each flag of the processor into a warning. a step on the way can raise one that the
 * result does not show, so only those stay that a part of the result stands for */
static void settle(const fexcept_t *before, long double re, long double im)
{
	int shown = FE_INEXACT;
	for (int i = 0; i < 2; i++) {
		long double part = i ? im : re;
		if (isnan(part))
			shown |= FE_INVALID;
		else if (isinf(part))
			shown |= FE_OVERFLOW | FE_DIVBYZERO;
		else if (fabsl(part) < LDBL_MIN)
			shown |= FE_UNDERFLOW;
	}
	shown = fetestexcept(shown);
	fesetexceptflag(before, FE_ALL_EXCEPT);
	feraiseexcept(shown);
}

#define SETTLED(type, call, im) \
	fexcept_t before; \
	fegetexceptflag(&before, FE_ALL_EXCEPT); \
	type r = call; \
	settle(&before, r, im); \
	return r;
#define REAL(name) \
	long double name(long double x) { SETTLED(long double, raw_##name(x), 1) }
#define COMPLEX(name) \
	long double complex name(long double complex z) { SETTLED(long double complex, raw_##name(z), cimagl(r)) }

REAL(expl)
REAL(expm1l)
REAL(logl)
REAL(log2l)
REAL(log10l)
REAL(log1pl)
REAL(sinhl)
REAL(coshl)
REAL(tanhl)
REAL(asinhl)
REAL(acoshl)
REAL(erfl)
REAL(erfcl)
REAL(tgammal)
long double powl(long double x, long double y) { SETTLED(long double, raw_powl(x, y), 1) }
long double lgammal_r(long double x, int *sign) { SETTLED(long double, raw_lgammal_r(x, sign), 1) }

extern int signgam;
long double lgammal(long double x) { return lgammal_r(x, &signgam); }

COMPLEX(cexpl)
COMPLEX(clogl)
COMPLEX(csqrtl)
COMPLEX(csinhl)
COMPLEX(ccoshl)
COMPLEX(ctanhl)
COMPLEX(catanl)
COMPLEX(casinl)
COMPLEX(cacosl)
long double complex cpowl(long double complex z, long double complex w)
{
	SETTLED(long double complex, raw_cpowl(z, w), cimagl(r))
}

/* musl's lose digits in each precision: asin and acos with a large argument, atan next to 0,
 * log next to the circle of radius 1. the wide result rounds right */
double complex casin(double complex z) { return casinl(z); }
double complex cacos(double complex z) { return cacosl(z); }
double complex catan(double complex z) { return catanl(z); }
double complex clog(double complex z) { return clogl(z); }
float complex casinf(float complex z) { return casinl(z); }
float complex cacosf(float complex z) { return cacosl(z); }
float complex catanf(float complex z) { return catanl(z); }
float complex clogf(float complex z) { return clogl(z); }
