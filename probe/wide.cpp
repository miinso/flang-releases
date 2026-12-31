// long double: the functions of the C++ and of the C library, against points of 40 digits
#include <cmath>
#include <complex>
#include <cfloat>
#include <cstdio>
#include <cstdlib>
#include <cstring>
struct Point { const char *name, *x, *y, *re, *im; };
const Point points[] = {
#include "points.inc"
};
typedef long double L; typedef std::complex<L> C;
#define X(F) C c_##F(const C &z) { auto y{__builtin_c##F##l(__builtin_complex(z.real(), z.imag()))}; return reinterpret_cast<C &>(y); }
#define FUNCS X(acos) X(asin) X(atan) X(cosh) X(exp) X(log) X(sinh) X(sqrt) X(tanh)
FUNCS
#undef X
double worst(const char *name, C (*f)(const C &), int &bad) {
  double w = 0; bad = 0;
  for (auto &p : points) if (!strcmp(p.name, name)) {
    L re = strtold(p.re, 0), im = strtold(p.im, 0), size = hypotl(re, im); if (!std::isfinite(size) || size < LDBL_MIN / LDBL_EPSILON) continue;
    C r = f(C(strtold(p.x, 0), strtold(p.y, 0)));
    double e = hypotl(r.real() - re, r.imag() - im) / size / LDBL_EPSILON;
    if (!(e <= 20)) bad++; if (!(e <= w)) w = e; }
  return w;
}
int main() {
  int a, b;
#define X(F) { double u = worst("c" #F "l", [](const C &z) { return std::F(z); }, a), v = worst("c" #F "l", c_##F, b); printf("wide   %-5s C++ %9.3g beyond 20: %3d   C %9.3g beyond 20: %3d\n", #F, u, a, v, b); }
  FUNCS
}
