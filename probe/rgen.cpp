// points of the real functions with their right values, from the 80 bit functions of glibc
#include <cmath>
#include <cstdio>
#include <random>
typedef long double L;
struct Fn { const char *name; L (*f)(L); double lo, hi; };
const Fn fns[] = {{"acos", acosl, -1, 1}, {"acosh", acoshl, 1, 1e4}, {"asin", asinl, -1, 1}, {"asinh", asinhl, -1e4, 1e4}, {"atan", atanl, -1e4, 1e4},
  {"atanh", atanhl, -1, 1}, {"cos", cosl, -1e4, 1e4}, {"cosh", coshl, -80, 80}, {"erf", erfl, -6, 6}, {"erfc", erfcl, -6, 9}, {"exp", expl, -80, 80},
  {"tgamma", tgammal, -20, 34}, {"log", logl, 0, 1e4}, {"log10", log10l, 0, 1e4}, {"lgamma", lgammal, 0, 1e4}, {"sin", sinl, -1e4, 1e4}, {"sinh", sinhl, -80, 80},
  {"tan", tanl, -1e4, 1e4}, {"tanh", tanhl, -20, 20}};
int main(int, char **v) {
  FILE *o = fopen(v[1], "wb");
  for (auto &fn : fns) for (int s = 0; s < 2; s++) {
    std::mt19937 g(11); std::uniform_real_distribution<double> e(-1, 1), u(fn.lo, fn.hi), small(-2.5, 2.5);
    for (int i = 0; i < 6000; i++) {
      double x;
      switch (i % 4) {
        case 0: x = u(g); break;
        case 1: x = small(g); break;
        case 2: x = std::pow(10, -4 + 4 * e(g)) * (e(g) < 0 ? -1 : 1); break;
        default: x = std::round(4 * e(g)) * M_PI_4 * (i % 8 < 4 ? 1 : M_2_PI * 2 / 2) + std::pow(10, -5 + 4 * e(g)) * e(g); }
      if (!s) x = (float)x;
      if (x < fn.lo || x > fn.hi) x = s ? (fn.lo + fn.hi) / 3 : (float)((fn.lo + fn.hi) / 3);
      L r = fn.f(x); double q[4] = {x, 0, (double)r, 0}; q[3] = std::isfinite(q[2]) ? (double)(r - q[2]) : 0;
      fwrite(q, 8, 4, o); } }
  return fclose(o);
}
