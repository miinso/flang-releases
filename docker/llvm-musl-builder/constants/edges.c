/* prints edges.inc: what the C library of the host gives at the edges of the plane */
#include <complex.h>
#include <math.h>
#include <stdio.h>

static const char *text(long double v)
{
	static char b[4][64];
	static int i;
	char *t = b[i++ & 3];
	if (isnan(v)) return "nan";
	if (isinf(v)) return v > 0 ? "inf" : "-inf";
	snprintf(t, 64, "%.36Lg", v);
	return t;
}

int main(void)
{
#define F(f) {#f, f}
	struct { const char *name; long double complex (*f)(long double complex); } fs[] = {
		F(cexpl), F(clogl), F(csqrtl), F(csinhl), F(ccoshl), F(ctanhl), F(catanl), F(casinl), F(cacosl)};
	long double xs[] = {0.0L, -0.0L, 1.5L, -1.5L, INFINITY, -INFINITY, NAN}, ys[] = {0.0L, 1.5L, 2.5L, INFINITY, NAN};
	for (int f = 0; f < 9; f++)
		for (int i = 0; i < 7; i++)
			for (int j = 0; j < 5; j++) {
				if (isfinite(xs[i]) && xs[i] && isfinite(ys[j]) && ys[j]) continue;
				/* a sign that the standard leaves open: sinh of an infinity and cosh of a zero, with no angle */
				if (!isfinite(ys[j]) && ((f == 3 && isinf(xs[i])) || (f == 4 && xs[i] == 0))) continue;
				/* and cosh of nan + 0i */
				if (f == 4 && isnan(xs[i]) && ys[j] == 0) continue;
				long double complex v = fs[f].f(CMPLXL(xs[i], ys[j]));
				printf("{\"%s\", \"%s\", \"%s\", \"%s\", \"%s\"},\n", fs[f].name, text(xs[i]), text(ys[j]), text(creall(v)), text(cimagl(v)));
			}
	return 0;
}
