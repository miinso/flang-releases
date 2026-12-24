/* asin and acos of complex constants. with a large argument musl's lose their digits, and
 * openlibm's take the wrong branch. the formulas are those of W. Kahan, "Branch Cuts for
 * Complex Elementary Functions" (1987). musl builds asinh and acosh on these functions */
#include <complex.h>
#include <math.h>

long double complex casinl(long double complex z)
{
	long double x = creall(z), y = cimagl(z);
	long double complex a = csqrtl(CMPLXL(1 - x, -y)), b = csqrtl(CMPLXL(1 + x, y));

	return CMPLXL(atan2l(x, creall(a) * creall(b) - cimagl(a) * cimagl(b)),
	              asinhl(creall(a) * cimagl(b) - cimagl(a) * creall(b)));
}

long double complex cacosl(long double complex z)
{
	long double x = creall(z), y = cimagl(z);
	long double complex a = csqrtl(CMPLXL(1 - x, -y)), b = csqrtl(CMPLXL(1 + x, y));

	return CMPLXL(2 * atan2l(creall(a), creall(b)),
	              asinhl(creall(b) * cimagl(a) - cimagl(b) * creall(a)));
}

/* the compiler is in no hurry, and the wider type rounds right */
double complex casin(double complex z) { return casinl(z); }
double complex cacos(double complex z) { return cacosl(z); }
float complex casinf(float complex z) { return casinl(z); }
float complex cacosf(float complex z) { return cacosl(z); }
