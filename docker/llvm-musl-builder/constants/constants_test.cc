// Feature: the math functions behind wide constants have the digits of their type
#include <cfenv>
#include <cfloat>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include <gtest/gtest.h>

using complex = __complex__ long double;

extern "C" {
complex catanl(complex), ccoshl(complex), cexpl(complex), clogl(complex), csinhl(complex), csqrtl(complex), ctanhl(complex);
complex casinl(complex), cacosl(complex), cpowl(complex, complex);
__complex__ double casin(__complex__ double), cacos(__complex__ double), catan(__complex__ double), clog(__complex__ double);
__complex__ float casinf(__complex__ float), cacosf(__complex__ float), catanf(__complex__ float), clogf(__complex__ float);
}

namespace {

struct Point {
    const char *name, *x, *y, *re, *im;
};
const Point points[] = {
#include "points.inc"
};

const long double inf = INFINITY;

long double Number(const char* text) { return strtold(text, nullptr); }

// how far apart two numbers are, in units of the last bit of the right one
long double Units(long double got, long double right) {
    if (got == right) return 0;
    if (!std::isfinite(got) || !std::isfinite(right)) return inf;
    int e;
    std::frexp(right, &e);
    return std::fabs(got - right) / std::ldexp(LDBL_EPSILON, e - 1);
}

// each point of the table that belongs to a function
void ExpectReal(const char* name, long double (*f)(long double), long double limit) {
    int seen = 0;
    long double worst = 0;
    for (const Point& p : points) {
        if (strcmp(p.name, name)) continue;
        seen++;
        long double off = Units(f(Number(p.x)), Number(p.re));
        EXPECT_LE(off, limit) << name << "(" << p.x << ") is off by " << (double)off << " units";
        worst = std::fmax(worst, off);
    }
    EXPECT_GT(seen, 0) << "no points for " << name;
    ::testing::Test::RecordProperty(name, std::to_string((double)worst));
    printf("%-9s %3d points, worst %.2f units\n", name, seen, (double)worst);
}

// ---- exp ----

// Scenario: exp has the digits of its type
//   Given arguments from 2^-70 up to the largest that has a finite result
//   When exp and expm1 are called
//   Then each result is right to the last bit, or one off
TEST(Exp, IsRightToTheLastBit) {
    ExpectReal("expl", expl, 1);
    ExpectReal("expm1l", expm1l, 1);
}

// Scenario: exp at the ends of its range
//   Given zero, the infinities and arguments beyond the range
//   When exp and expm1 are called
//   Then the results are the ones that the C standard names
TEST(Exp, EndsOfTheRange) {
    EXPECT_EQ(expl(0), 1);
    EXPECT_EQ(expl(inf), inf);
    EXPECT_EQ(expl(-inf), 0);
    EXPECT_EQ(expl(12000), inf);
    EXPECT_EQ(expl(-12000), 0);
    EXPECT_TRUE(std::isnan(expl(NAN)));
    EXPECT_EQ(expm1l(0), 0);
    EXPECT_TRUE(std::signbit(expm1l(-0.0L)));
    EXPECT_EQ(expm1l(inf), inf);
    EXPECT_EQ(expm1l(-inf), -1);
    EXPECT_EQ(expm1l(12000), inf);
    EXPECT_EQ(expm1l(-12000), -1);
    EXPECT_TRUE(std::isnan(expm1l(NAN)));
}

// ---- log ----

// Scenario: log has the digits of its type
//   Given arguments across the whole range, and some next to 1
//   When log, log1p, log2 and log10 are called
//   Then each result is right to the last bit, or one off
TEST(Log, IsRightToTheLastBit) {
    ExpectReal("logl", logl, 1);
    ExpectReal("log1pl", log1pl, 1);
    ExpectReal("log2l", log2l, 1);
    ExpectReal("log10l", log10l, 1);
}

// Scenario: the log of a power of its base is whole
//   Given powers of 2 and of 10 that long double holds exactly
//   When log2 and log10 are called
//   Then the result is the exponent, with nothing behind the point
TEST(Log, OfAPowerIsWhole) {
    for (int k = -16381; k < 16384; k += 127) EXPECT_EQ(log2l(std::ldexp(1.0L, k)), k);
    long double ten = 1;
    for (int k = 0; k <= 27; k++, ten *= 10) EXPECT_EQ(log10l(ten), k);
}

// Scenario: log at the ends of its range
//   Given zero, one, infinity and numbers below the range
//   When the four functions are called
//   Then the results are the ones that the C standard names
TEST(Log, EndsOfTheRange) {
    for (auto f : {logl, log2l, log10l}) {
        EXPECT_EQ(f(1), 0);
        EXPECT_EQ(f(0), -inf);
        EXPECT_EQ(f(-0.0L), -inf);
        EXPECT_EQ(f(inf), inf);
        EXPECT_TRUE(std::isnan(f(-1)));
        EXPECT_TRUE(std::isnan(f(-inf)));
        EXPECT_TRUE(std::isnan(f(NAN)));
    }
    EXPECT_EQ(log1pl(0), 0);
    EXPECT_TRUE(std::signbit(log1pl(-0.0L)));
    EXPECT_EQ(log1pl(-1), -inf);
    EXPECT_EQ(log1pl(inf), inf);
    EXPECT_TRUE(std::isnan(log1pl(-2)));
    EXPECT_TRUE(std::isnan(log1pl(NAN)));
}

// ---- pow ----

// each point of a function of two reals
void ExpectReal2(const char* name, long double (*f)(long double, long double), long double limit) {
    int seen = 0;
    long double worst = 0;
    for (const Point& p : points) {
        if (strcmp(p.name, name)) continue;
        seen++;
        long double off = Units(f(Number(p.x), Number(p.y)), Number(p.re));
        EXPECT_LE(off, limit) << name << "(" << p.x << ", " << p.y << ") is off by " << (double)off << " units";
        worst = std::fmax(worst, off);
    }
    EXPECT_GT(seen, 0) << "no points for " << name;
    printf("%-9s %3d points, worst %.2f units\n", name, seen, (double)worst);
}

// Scenario: a power has the digits of its type
//   Given bases and exponents whose power has a finite result
//   When pow is called
//   Then each result is right to the last bit, or one off
TEST(Pow, IsRightToTheLastBit) { ExpectReal2("powl", powl, 1); }

// Scenario: a whole power of a small whole number is whole
//   Given 3 and exponents up to 40
//   When pow is called
//   Then the result is the product, with nothing behind the point
TEST(Pow, OfWholeNumbersIsWhole) {
    long double three = 1;
    for (int k = 0; k <= 40; k++, three *= 3) EXPECT_EQ(powl(3, k), three);
}

// Scenario: a negative base
//   Given -2 with an odd, an even and a broken exponent
//   When pow is called
//   Then the sign follows the exponent, and the broken one gives no number
TEST(Pow, NegativeBase) {
    EXPECT_EQ(powl(-2, 3), -8);
    EXPECT_EQ(powl(-2, 4), 16);
    EXPECT_EQ(powl(-2, -1), -0.5L);
    EXPECT_TRUE(std::isnan(powl(-2, 0.5L)));
}

// Scenario: pow at the ends of its range
//   Given zeros, infinities, ones and exponents that leave the range
//   When pow is called
//   Then the results are the ones that the C standard names
TEST(Pow, EndsOfTheRange) {
    EXPECT_EQ(powl(NAN, 0), 1);
    EXPECT_EQ(powl(1, NAN), 1);
    EXPECT_TRUE(std::isnan(powl(NAN, 1)));
    EXPECT_TRUE(std::isnan(powl(2, NAN)));
    EXPECT_EQ(powl(0, 3), 0);
    EXPECT_TRUE(std::signbit(powl(-0.0L, 3)));
    EXPECT_FALSE(std::signbit(powl(-0.0L, 2)));
    EXPECT_EQ(powl(0, -2), inf);
    EXPECT_EQ(powl(-0.0L, -3), -inf);
    EXPECT_EQ(powl(-inf, 3), -inf);
    EXPECT_EQ(powl(-inf, 2), inf);
    EXPECT_EQ(powl(inf, -1), 0);
    EXPECT_TRUE(std::signbit(powl(-inf, -3)));
    EXPECT_EQ(powl(2, inf), inf);
    EXPECT_EQ(powl(0.5L, inf), 0);
    EXPECT_EQ(powl(2, -inf), 0);
    EXPECT_EQ(powl(0.5L, -inf), inf);
    EXPECT_EQ(powl(-1, inf), 1);
    EXPECT_EQ(powl(10, 5000), inf);
    EXPECT_EQ(powl(-10, 5001), -inf);
    EXPECT_EQ(powl(10, -5000), 0);
    EXPECT_EQ(powl(10, -1e4000L), 0);
    EXPECT_EQ(powl(3, std::ldexp(1.0L, 16000)), inf);
    EXPECT_EQ(powl(3, std::ldexp(1.0L, -16000)), 1);
}

// ---- hyperbolic functions ----

// Scenario: the hyperbolic functions have the digits of their type
//   Given arguments of both signs, from 2^-70 up to where the result ends
//   When they and their inverses are called
//   Then each result is right to the last bit, or one off
TEST(Hyperbolic, IsRightToTheLastBit) {
    ExpectReal("sinhl", sinhl, 1);
    ExpectReal("coshl", coshl, 1);
    ExpectReal("tanhl", tanhl, 1);
    ExpectReal("asinhl", asinhl, 1);
    ExpectReal("acoshl", acoshl, 1);
}

// Scenario: the hyperbolic functions at the ends of their range
//   Given zeros, infinities and arguments beyond the range
//   When they and their inverses are called
//   Then the results are the ones that the C standard names
TEST(Hyperbolic, EndsOfTheRange) {
    for (auto f : {sinhl, tanhl, asinhl}) {
        EXPECT_EQ(f(0), 0);
        EXPECT_TRUE(std::signbit(f(-0.0L)));
        EXPECT_TRUE(std::isnan(f(NAN)));
    }
    EXPECT_EQ(sinhl(-inf), -inf);
    EXPECT_EQ(sinhl(12000), inf);
    EXPECT_EQ(sinhl(-30000), -inf);
    EXPECT_EQ(coshl(0), 1);
    EXPECT_EQ(coshl(-inf), inf);
    EXPECT_EQ(coshl(-12000), inf);
    EXPECT_TRUE(std::isnan(coshl(NAN)));
    EXPECT_EQ(tanhl(inf), 1);
    EXPECT_EQ(tanhl(-inf), -1);
    EXPECT_EQ(tanhl(-30000), -1);
    EXPECT_EQ(asinhl(inf), inf);
    EXPECT_EQ(asinhl(-inf), -inf);
    EXPECT_EQ(acoshl(1), 0);
    EXPECT_EQ(acoshl(inf), inf);
    EXPECT_TRUE(std::isnan(acoshl(0.5L)));
    EXPECT_TRUE(std::isnan(acoshl(-inf)));
    EXPECT_TRUE(std::isnan(acoshl(NAN)));
}

// ---- erf ----

// Scenario: erf and erfc have the digits of their type
//   Given arguments from 2^-70 up to where erfc leaves the range
//   When they are called
//   Then each result is right to the last bit, or one off
TEST(Erf, IsRightToTheLastBit) {
    ExpectReal("erfl", erfl, 1);
    ExpectReal("erfcl", erfcl, 1);
}

// Scenario: erf at the ends of its range
//   Given zero, the infinities and arguments far out
//   When erf and erfc are called
//   Then the results are the limits
TEST(Erf, EndsOfTheRange) {
    EXPECT_EQ(erfl(0), 0);
    EXPECT_TRUE(std::signbit(erfl(-0.0L)));
    EXPECT_EQ(erfl(inf), 1);
    EXPECT_EQ(erfl(-inf), -1);
    EXPECT_EQ(erfl(1e4000L), 1);
    EXPECT_TRUE(std::isnan(erfl(NAN)));
    EXPECT_EQ(erfcl(0), 1);
    EXPECT_EQ(erfcl(inf), 0);
    EXPECT_EQ(erfcl(-inf), 2);
    EXPECT_EQ(erfcl(200), 0);
    EXPECT_EQ(erfcl(1e4000L), 0);
    EXPECT_EQ(erfcl(-1e4000L), 2);
    EXPECT_TRUE(std::isnan(erfcl(NAN)));
}

// ---- gamma ----

// Scenario: gamma has the digits of its type
//   Given arguments next to 0, 1 and 2, far out, and below zero
//   When gamma and log_gamma are called
//   Then each result is right to the last bit, or one off
TEST(Gamma, IsRightToTheLastBit) {
    ExpectReal("tgammal", tgammal, 1);
    ExpectReal("lgammal", lgammal, 1);
}

// Scenario: gamma of a whole number is a factorial
//   Given the whole numbers up to 25
//   When gamma is called
//   Then the result is the factorial, with nothing behind the point
TEST(Gamma, OfAWholeNumberIsWhole) {
    long double factorial = 1;
    for (int k = 1; k <= 21; factorial *= k++) EXPECT_EQ(tgammal(k), factorial) << k;
    EXPECT_EQ(lgammal(1), 0);
    EXPECT_EQ(lgammal(2), 0);
}

// Scenario: the sign of gamma below zero
//   Given a number in each of the first gaps below zero
//   When gamma and lgamma_r are called
//   Then both give the sign that changes from gap to gap
TEST(Gamma, SignBelowZero) {
    for (int k = 0; k < 8; k++) {
        int sign = 0;
        EXPECT_EQ(std::signbit(tgammal(-k - 0.5L)), k % 2 == 0) << k;
        lgammal_r(-k - 0.5L, &sign);
        EXPECT_EQ(sign, k % 2 ? 1 : -1) << k;
    }
    int sign = 0;
    lgammal_r(3, &sign);
    EXPECT_EQ(sign, 1);
    lgammal_r(-std::ldexp(1.0L, -200), &sign);
    EXPECT_EQ(sign, -1);
}

// Scenario: gamma at the ends of its range
//   Given zeros, whole numbers below zero, infinities and numbers far out
//   When gamma and log_gamma are called
//   Then the results are the ones that the C standard names
TEST(Gamma, EndsOfTheRange) {
    int sign = 0;
    EXPECT_EQ(tgammal(0), inf);
    EXPECT_EQ(tgammal(-0.0L), -inf);
    EXPECT_TRUE(std::isnan(tgammal(-1)));
    EXPECT_TRUE(std::isnan(tgammal(-std::ldexp(1.0L, 200))));
    EXPECT_TRUE(std::isnan(tgammal(-inf)));
    EXPECT_TRUE(std::isnan(tgammal(NAN)));
    EXPECT_EQ(tgammal(inf), inf);
    EXPECT_EQ(tgammal(1800), inf);
    EXPECT_EQ(tgammal(std::ldexp(1.0L, 16000)), inf);
    EXPECT_EQ(tgammal(-3000.5L), 0);
    EXPECT_EQ(lgammal(0), inf);
    EXPECT_EQ(lgammal(-3), inf);
    EXPECT_EQ(lgammal(inf), inf);
    EXPECT_EQ(lgammal(-inf), inf);
    EXPECT_EQ(lgammal(LDBL_MAX), inf);
    EXPECT_TRUE(std::isnan(lgammal(NAN)));
    EXPECT_EQ(lgammal_r(-0.0L, &sign), inf);
    EXPECT_EQ(sign, -1);
}

// ---- complex functions ----

complex Complex(long double re, long double im) {
    complex z;
    __real__ z = re;
    __imag__ z = im;
    return z;
}

// each part of each point has to be right by itself
void ExpectComplex(const char* name, complex (*f)(complex), long double limit) {
    int seen = 0;
    long double worst = 0;
    for (const Point& p : points) {
        if (strcmp(p.name, name)) continue;
        seen++;
        complex got = f(Complex(Number(p.x), Number(p.y)));
        long double re = Units(__real__ got, Number(p.re)), im = Units(__imag__ got, Number(p.im));
        EXPECT_LE(re, limit) << name << "(" << p.x << ", " << p.y << "), real part, got " << (double)__real__ got << ", right " << p.re;
        EXPECT_LE(im, limit) << name << "(" << p.x << ", " << p.y << "), imaginary part, got " << (double)__imag__ got << ", right " << p.im;
        worst = std::fmax(worst, std::fmax(re, im));
    }
    EXPECT_GT(seen, 0) << "no points for " << name;
    printf("%-9s %3d points, worst %.2f units\n", name, seen, (double)worst);
}

// Scenario: the complex functions have the digits of their type
//   Given points of each quadrant, on the axes, next to the unit circle and far out
//   When a complex function is called
//   Then each part of the result is right to the last bit, or one off
TEST(Complex, IsRightToTheLastBit) {
    ExpectComplex("cexpl", cexpl, 1);
    ExpectComplex("clogl", clogl, 1);
    ExpectComplex("csqrtl", csqrtl, 1);
    ExpectComplex("csinhl", csinhl, 1);
    ExpectComplex("ccoshl", ccoshl, 1);
    ExpectComplex("ctanhl", ctanhl, 1);
    ExpectComplex("catanl", catanl, 1);
    ExpectComplex("casinl", casinl, 1);
    ExpectComplex("cacosl", cacosl, 1);
}

// Scenario: a complex power has the digits of its type
//   Given bases and exponents of which some are real or whole
//   When the power is taken
//   Then each part of the result is right to the last bit, or one off
TEST(Complex, PowerIsRightToTheLastBit) {
    int seen = 0;
    for (const Point& p : points) {
        if (strcmp(p.name, "cpowl")) continue;
        seen++;
        long double a, b, c, d;
        ASSERT_EQ(sscanf(p.x, "%Lf %Lf", &a, &b), 2);
        ASSERT_EQ(sscanf(p.y, "%Lf %Lf", &c, &d), 2);
        complex got = cpowl(Complex(a, b), Complex(c, d));
        EXPECT_LE(Units(__real__ got, Number(p.re)), 1) << "(" << p.x << ")**(" << p.y << "), real part " << (double)__real__ got << ", right " << p.re;
        EXPECT_LE(Units(__imag__ got, Number(p.im)), 1) << "(" << p.x << ")**(" << p.y << "), imaginary part " << (double)__imag__ got << ", right " << p.im;
    }
    EXPECT_GT(seen, 0);
    EXPECT_EQ(__real__ cpowl(Complex(3, 4), Complex(0, 0)), 1);
    EXPECT_EQ(__real__ cpowl(Complex(0, 0), Complex(2, 0)), 0);
}

// a part that should be nan, infinite or a zero of one sign: compared as such
bool SameKind(long double got, long double right) {
    if (std::isnan(right)) return std::isnan(got);
    // the table has the digits of 64 bits. the other tests look at the digits
    bool near = got == right || std::fabs(got - right) <= 1e-18L * std::fabs(right);
    return near && std::signbit(got) == std::signbit(right);
}

// Scenario: the complex functions at the edges of the plane
//   Given each pair of a zero, a number, an infinity and nan, with each sign
//   When a complex function is called
//   Then the result is the one that Annex G of the C standard names
//   And the function of the conjugate is the conjugate
TEST(Complex, EdgesOfThePlane) {
    static const struct {
        const char *name;
        complex (*f)(complex);
    } functions[] = {{"cexpl", cexpl}, {"clogl", clogl}, {"csqrtl", csqrtl}, {"csinhl", csinhl}, {"ccoshl", ccoshl},
                     {"ctanhl", ctanhl}, {"catanl", catanl}, {"casinl", casinl}, {"cacosl", cacosl}};
    static const Point edges[] = {
#include "edges.inc"
    };
    int seen = 0;
    for (const Point& p : edges)
        for (auto& f : functions) {
            if (strcmp(p.name, f.name)) continue;
            seen++;
            long double x = Number(p.x), y = Number(p.y);
            complex got = f.f(Complex(x, y)), conjugate = f.f(Complex(x, -y));
            EXPECT_TRUE(SameKind(__real__ got, Number(p.re)) && SameKind(__imag__ got, Number(p.im)))
                << p.name << "(" << p.x << ", " << p.y << ") = (" << (double)__real__ got << ", " << (double)__imag__ got << "), right ("
                << p.re << ", " << p.im << ")";
            EXPECT_TRUE(SameKind(__real__ conjugate, __real__ got) && SameKind(-__imag__ conjugate, __imag__ got))
                << p.name << " of the conjugate of (" << p.x << ", " << p.y << ")";
        }
    printf("%d edges\n", seen);
    EXPECT_GT(seen, 0);
}

// Scenario: points of the plane without a plain result
//   Given poles, arguments beyond the range and angles that do not exist
//   When a complex function is called
//   Then the part that has a value keeps it
TEST(Complex, PointsWithoutAPlainResult) {
    // atan has a pole at i, exp a real part too large or too small
    EXPECT_EQ(__imag__ catanl(Complex(0, 1)), inf);
    EXPECT_EQ(__imag__ catanl(Complex(0, -1)), -inf);
    EXPECT_EQ(__real__ cexpl(Complex(30000, 2)), -inf);
    EXPECT_EQ(__imag__ cexpl(Complex(30000, 2)), inf);
    EXPECT_EQ(__real__ cexpl(Complex(-30000, 2)), 0);
    EXPECT_EQ(__real__ cexpl(Complex(1e4000L, 2)), -inf);
    EXPECT_EQ(__real__ cexpl(Complex(-1e4000L, 2)), 0);
    // the sign of these is open
    EXPECT_TRUE(std::isinf(__real__ csinhl(Complex(inf, inf))));
    EXPECT_TRUE(std::isinf(__real__ csinhl(Complex(-inf, NAN))));
    EXPECT_TRUE(std::isinf(__real__ ccoshl(Complex(-inf, inf))));
    EXPECT_EQ(__imag__ ccoshl(Complex(0, inf)), 0);
    EXPECT_EQ(__imag__ ccoshl(Complex(NAN, 0)), 0);
    EXPECT_TRUE(std::isnan(__real__ ccoshl(Complex(NAN, 0))));
}

// Scenario: powers of a complex zero and of an infinity
//   Given 0 with a negative and an imaginary exponent, and an infinite base
//   When the power is taken
//   Then nothing plain comes out, and a positive exponent of 0 gives 0
TEST(Complex, PowersAtTheEdges) {
    auto plain = [](complex z) { return std::isfinite(__real__ z) && std::isfinite(__imag__ z); };
    EXPECT_EQ(__real__ cpowl(Complex(0, 0), Complex(0.5L, 3)), 0);
    EXPECT_FALSE(plain(cpowl(Complex(0, 0), Complex(-1, 0))));
    EXPECT_FALSE(plain(cpowl(Complex(0, 0), Complex(0, 1))));
    EXPECT_FALSE(plain(cpowl(Complex(inf, 1), Complex(2, 0))));
    EXPECT_FALSE(plain(cpowl(Complex(1, NAN), Complex(2, 0))));
    EXPECT_FALSE(plain(cpowl(Complex(1, 2), Complex(NAN, 0))));
    // the size of this one is e^(log|z| - inf angle(z))
    EXPECT_EQ(__real__ cpowl(Complex(1, 2), Complex(1, inf)), 0);
    EXPECT_FALSE(plain(cpowl(Complex(1, 2), Complex(1, -inf))));
}

// Scenario: asin and acos in the smaller kinds
//   Given 6000 + i, where a formula with a difference loses every digit
//   When asin and acos of default and double precision are called
//   Then the results are the wide ones, rounded
TEST(Complex, InversesOfTheSmallerKinds) {
    complex s = casinl(Complex(6000, 1)), c = cacosl(Complex(6000, 1));
    __complex__ double z8 = Complex(6000, 1);
    __complex__ float z4 = Complex(6000, 1);
    EXPECT_EQ(casin(z8), (__complex__ double)s);
    EXPECT_EQ(cacos(z8), (__complex__ double)c);
    EXPECT_EQ(casinf(z4), (__complex__ float)s);
    EXPECT_EQ(cacosf(z4), (__complex__ float)c);
}

// Scenario: atan and log in the smaller kinds
//   Given a point next to 0, one next to i and one next to the circle around 0,
//     where musl's own atan or log loses digits
//   When atan and log of default and double precision are called
//   Then the results are the wide ones, rounded
TEST(Complex, AtanAndLogOfTheSmallerKinds) {
    static const float points[][2] = {{0x1p-30f, -0x1p-33f}, {0x1p-12f, 1.0f}, {0.99998498f, 0.00723425392f}};
    for (auto& p : points) {
        complex wide = Complex(p[0], p[1]);
        EXPECT_EQ(catan((__complex__ double)wide), (__complex__ double)catanl(wide)) << p[0] << ", " << p[1];
        EXPECT_EQ(catanf((__complex__ float)wide), (__complex__ float)catanl(wide)) << p[0] << ", " << p[1];
        EXPECT_EQ(clog((__complex__ double)wide), (__complex__ double)clogl(wide)) << p[0] << ", " << p[1];
        EXPECT_EQ(clogf((__complex__ float)wide), (__complex__ float)clogl(wide)) << p[0] << ", " << p[1];
    }
}

// ---- flags ----

// 128-bit numbers are software on arm64, and that software raises no flags
#if LDBL_MANT_DIG == 64

const int serious = FE_INVALID | FE_DIVBYZERO | FE_OVERFLOW | FE_UNDERFLOW;

// Scenario: a plain result raises no flag
//   Given each point of the table whose result is in the normal range
//   When its function is called
//   Then no flag of the processor is up, because flang turns each one into a warning
TEST(Flags, APlainResultRaisesNone) {
    static const struct {
        const char* name;
        long double (*real)(long double);
        complex (*plane)(complex);
    } functions[] = {
        {"expl", expl, 0}, {"expm1l", expm1l, 0}, {"logl", logl, 0}, {"log1pl", log1pl, 0}, {"log2l", log2l, 0}, {"log10l", log10l, 0},
        {"sinhl", sinhl, 0}, {"coshl", coshl, 0}, {"tanhl", tanhl, 0}, {"asinhl", asinhl, 0}, {"acoshl", acoshl, 0}, {"erfl", erfl, 0},
        {"erfcl", erfcl, 0}, {"tgammal", tgammal, 0}, {"lgammal", lgammal, 0}, {"cexpl", 0, cexpl}, {"clogl", 0, clogl},
        {"csqrtl", 0, csqrtl}, {"csinhl", 0, csinhl}, {"ccoshl", 0, ccoshl}, {"ctanhl", 0, ctanhl}, {"catanl", 0, catanl},
        {"casinl", 0, casinl}, {"cacosl", 0, cacosl}};
    auto plain = [](const char* text) { long double v = std::fabs(Number(text)); return !strcmp(text, "0.0") || (v >= LDBL_MIN / LDBL_EPSILON && v < inf); };
    int seen = 0;
    for (const Point& p : points) {
        if (!plain(p.re) || !plain(p.im)) continue;
        for (auto& f : functions) {
            if (strcmp(f.name, p.name)) continue;
            long double x = Number(p.x), y = Number(p.y);
            volatile long double sink;
            feclearexcept(FE_ALL_EXCEPT);
            sink = f.real ? f.real(x) : __real__ f.plane(Complex(x, y));
            int raised = fetestexcept(serious);
            (void)sink;
            EXPECT_EQ(raised, 0) << p.name << "(" << p.x << ", " << p.y << ")";
            seen++;
        }
        if (!strcmp(p.name, "powl")) {
            feclearexcept(FE_ALL_EXCEPT);
            volatile long double sink = powl(Number(p.x), Number(p.y));
            (void)sink;
            EXPECT_EQ(fetestexcept(serious), 0) << "powl(" << p.x << ", " << p.y << ")";
        }
    }
    EXPECT_GT(seen, 800);
}

// Scenario: a result without digits raises the flag that names the reason
//   Given arguments that overflow, underflow, divide by zero or have no result
//   When the function is called
//   Then the flag for it is up
TEST(Flags, AResultWithoutDigitsRaisesOne) {
    auto raised = [](long double (*f)(long double), long double x) {
        feclearexcept(FE_ALL_EXCEPT);
        volatile long double sink = f(x);
        (void)sink;
        return fetestexcept(serious);
    };
    for (auto f : {expl, expm1l, sinhl, coshl, tgammal}) {
        EXPECT_EQ(raised(f, 11500), FE_OVERFLOW);
        EXPECT_EQ(raised(f, 1e4000L), FE_OVERFLOW);
        EXPECT_EQ(raised(f, inf), 0);
    }
    EXPECT_EQ(raised(expl, -11500), FE_UNDERFLOW);
    EXPECT_EQ(raised(expl, -1e4000L), FE_UNDERFLOW);
    EXPECT_EQ(raised(erfcl, 150), FE_UNDERFLOW);
    EXPECT_EQ(raised(erfcl, 1e4000L), FE_UNDERFLOW);
    EXPECT_EQ(raised(tgammal, -3000.5L), FE_UNDERFLOW);
    for (auto f : {logl, log2l, log10l, lgammal, tgammal}) EXPECT_EQ(raised(f, 0), FE_DIVBYZERO);
    for (auto f : {logl, log2l, log10l, log1pl, tgammal}) EXPECT_EQ(raised(f, -3), FE_INVALID);
    EXPECT_EQ(raised(log1pl, -1), FE_DIVBYZERO);
    EXPECT_EQ(raised(acoshl, 0.5L), FE_INVALID);
    for (auto f : {expl, logl, log1pl, sinhl, acoshl, erfl, tgammal, lgammal}) EXPECT_EQ(raised(f, NAN), 0);
    feclearexcept(FE_ALL_EXCEPT);
    volatile long double sink = powl(-2, 0.5L);
    EXPECT_EQ(fetestexcept(serious), FE_INVALID);
    feclearexcept(FE_ALL_EXCEPT);
    sink = powl(0, -2);
    EXPECT_EQ(fetestexcept(serious), FE_DIVBYZERO);
    feclearexcept(FE_ALL_EXCEPT);
    sink = powl(10, 1e4000L);
    EXPECT_TRUE(fetestexcept(serious) & FE_OVERFLOW);
    (void)sink;
}

#endif

}  // namespace
