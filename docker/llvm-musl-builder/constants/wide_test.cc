// Unit: numbers of two long doubles
#include "wide.h"

#include <gtest/gtest.h>

namespace {

const long double eps = LDBL_EPSILON;

// Scenario: a sum keeps what one long double would drop
//   Given 1 and a number far below its last bit
//   When they are added
//   Then the high part is 1 and the low part is the small number
TEST(Wide, SumKeepsTheSmallPart) {
    volatile long double one = 1, tiny = eps * eps;
    wide s = sum2(one, tiny);
    EXPECT_EQ(s.hi, 1);
    EXPECT_EQ(s.lo, eps * eps);
}

// Scenario: a product is exact
//   Given 1 + eps and 1 - eps
//   When they are multiplied
//   Then the result is 1 - eps^2, with the square in the low part
TEST(Wide, ProductIsExact) {
    volatile long double a = 1 + eps, b = 1 - eps;
    wide p = prod2(a, b);
    EXPECT_EQ(p.hi, 1);
    EXPECT_EQ(p.lo, -eps * eps);
}

// Scenario: a third times three is one
//   Given 1 / 3 as a wide number
//   When it is multiplied by 3
//   Then the distance from 1 is below the last bits of the low part
TEST(Wide, QuotientHasTheDigitsOfTwo) {
    wide third = div(widen(1), widen(3));
    EXPECT_NE(third.lo, 0);
    wide off = add(mul(third, widen(3)), widen(-1));
    EXPECT_LE(fabsl(off.hi), 4 * eps * eps);
}

// Scenario: the square of a root is the number
//   Given the root of 2 as a wide number
//   When it is squared
//   Then the distance from 2 is below the last bits of the low part
TEST(Wide, RootHasTheDigitsOfTwo) {
    wide r = root(widen(2));
    wide off = add(mul(r, r), widen(-2));
    EXPECT_LE(fabsl(off.hi), 8 * eps * eps);
    EXPECT_EQ(root(widen(0)).hi, 0);
}

// Scenario: a constant fills both parts
//   Given the digits of pi in doubles
//   When they become a wide number
//   Then the high part is pi rounded, and the low part is the rest
TEST(Wide, ConstantFillsBothParts) {
    wide pi = constant(PI);
    EXPECT_EQ(pi.hi, 3.14159265358979323846264338327950288419716939937510582L);
    EXPECT_NE(pi.lo, 0);
    EXPECT_LE(fabsl(pi.lo), 2 * eps);
}

// Scenario: a sum of numbers that cancel keeps the rest
//   Given 1, eps^2 and eps^4, and then the first two with a minus
//   When all of them are added
//   Then only eps^4 is left, which no wide number next to 1 can hold
TEST(Wide, LongSumKeepsWhatIsLeft) {
    long double t[] = {1, eps * eps, eps * eps * eps * eps, -1, -eps * eps};
    EXPECT_EQ(sum(t, 5).hi, eps * eps * eps * eps);
}

}  // namespace
