// points of the complex functions with their right values, from the 80 bit functions of glibc
#include <cmath>
#include <cstdio>
#include <random>
#define FUNCS X(acos) X(acosh) X(asin) X(asinh) X(atan) X(atanh) X(cos) X(cosh) X(exp) X(log) X(sin) X(sinh) X(sqrt) X(tan) X(tanh)
typedef long double L;
int main(int c, char **v) {
  FILE *o = fopen(v[1], "wb");
  const int n = 6000;
#define X(F) for (int s = 0; s < 2; s++) { std::mt19937 g(7); std::uniform_real_distribution<double> e(-4, 4), u(-1, 1), a(-6.3, 6.3); \
  for (int i = 0; i < n; i++) { double x, y, t; auto big = [&] { return std::pow(10, e(g)) * (u(g) < 0 ? -1 : 1); }; \
    switch (i % 5) { \
      case 0: x = big(); y = big(); break; \
      case 1: x = a(g); y = a(g); break; \
      case 2: t = a(g); y = 1 + std::pow(10, e(g) - 5) * u(g); x = y * std::cos(t); y *= std::sin(t); break; \
      case 3: x = M_PI_2 * std::round(2 * u(g)) + std::pow(10, e(g) - 6) * u(g); y = std::pow(10, e(g) - 6) * u(g); if (u(g) < 0) std::swap(x, y); break; \
      default: x = std::pow(10, e(g) - 5) * u(g); y = std::pow(10, e(g) - 5) * u(g); } \
    if (!s) x = (float)x, y = (float)y; \
    auto r = __builtin_c##F##l(__builtin_complex((L)x, (L)y)); L re = __real__ r, im = __imag__ r; \
    double q[6] = {x, y, (double)re, (double)(re - (double)re), (double)im, (double)(im - (double)im)}; \
    if (!std::isfinite(q[2])) q[3] = 0; if (!std::isfinite(q[4])) q[5] = 0; fwrite(q, 8, 6, o); } }
  FUNCS
  return fclose(o);
}
