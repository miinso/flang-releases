#include <cmath>
#include <cstdio>
#include <limits>
#define FUNCS X(acos) X(acosh) X(asin) X(asinh) X(atan) X(atanh) X(cos) X(cosh) X(erf) X(erfc) X(exp) X(tgamma) X(log) X(log10) X(lgamma) X(sin) X(sinh) X(tan) X(tanh)
template <class T, class F> void run(FILE *in, const char *name, F f) {
  double worst = 0, wx = 0; int bad = 0, inf = 0;
  for (int i = 0; i < 6000; i++) {
    double q[4]; if (fread(q, 8, 4, in) != 4) { puts("short file"); return; }
    if (!std::isfinite((T)q[2]) || std::fabs(q[2]) < 4 * std::numeric_limits<T>::min()) continue;
    T r = f((T)q[0]); double e = std::fabs((r - q[2]) - q[3]) / std::fabs(q[2]) / std::numeric_limits<T>::epsilon();
    if (!(e <= 1e300)) { inf++; continue; }
    bad += e > 20; if (e > worst) worst = e, wx = q[0];
  }
  printf("%-6s %-6s worst %9.3g at %.17g  beyond 20: %4d  infinite: %3d%s\n", sizeof(T) == 4 ? "single" : "double", name, worst, wx, bad, inf, worst > 8 || inf ? "  <<<" : "");
}
int main(int, char **v) {
  FILE *in = fopen(v[1], "rb");
#define X(F) run<float>(in, #F, [](float z) { return std::F(z); }); run<double>(in, #F, [](double z) { return std::F(z); });
  FUNCS
}
