// the functions that flang calls for complex constants, against the points of gen.cpp
#include <cmath>
#include <complex>
#include <cstdio>
#include <limits>
#define FUNCS X(acos) X(acosh) X(asin) X(asinh) X(atan) X(atanh) X(cos) X(cosh) X(exp) X(log) X(sin) X(sinh) X(sqrt) X(tan) X(tanh)
#ifdef LIBC
#define LIBM(T, F, S) inline std::complex<T> F(const std::complex<T> &x) { \
    auto y{__builtin_c##F##S(__builtin_complex(x.real(), x.imag()))}; \
    return reinterpret_cast<std::complex<T> &>(y); }
#define X(F) LIBM(float, F, f) LIBM(double, F, )
namespace lib { FUNCS }
#undef X
#else
namespace lib = std;
#endif
template <class T, class F> void run(FILE *in, const char *name, F f) {
  double worst = 0, wx = 0, wy = 0, inf_x = 0, inf_y = 0; int bad = 0, inf = 0;
  for (int i = 0; i < 6000; i++) {
    double q[6]; if (fread(q, 8, 6, in) != 6) { puts("short file"); return; }
    if (!std::isfinite((T)q[2]) || !std::isfinite((T)q[4])) continue;
    double size = std::hypot(q[2], q[4]); if (size < 4 * std::numeric_limits<T>::min()) continue;
    std::complex<T> r = f(std::complex<T>((T)q[0], (T)q[1]));
    double e = std::hypot((r.real() - q[2]) - q[3], (r.imag() - q[4]) - q[5]) / size / std::numeric_limits<T>::epsilon();
    if (!(e <= 1e300)) { if (!inf++) inf_x = q[0], inf_y = q[1]; continue; }
    bad += e > 20; if (e > worst) worst = e, wx = q[0], wy = q[1];
  }
  printf("%-6s %-5s worst %9.3g at (%.9g, %.9g)  beyond 20: %4d  infinite: %3d", sizeof(T) == 4 ? "single" : "double", name, worst, wx, wy, bad, inf);
  if (inf) printf(" first (%.9g, %.9g)", inf_x, inf_y);
  puts(worst > 20 || inf ? "  <<<" : "");
}
int main(int, char **v) {
  FILE *in = fopen(v[1], "rb");
#define X(F) run<float>(in, #F, [](const std::complex<float> &z) { return lib::F(z); }); run<double>(in, #F, [](const std::complex<double> &z) { return lib::F(z); });
  FUNCS
}
