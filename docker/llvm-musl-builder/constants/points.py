"""writes points.inc: right values of the functions in constants.c, by mpmath.

usage: python3 points.py > points.inc

each input fits both kinds of long double, 64 bits and 113
"""
import mpmath as mp

mp.mp.dps = 160
F = mp.mpf
two = F(2)


def text(x):
    """a short decimal if it is exact, else hex"""
    x = F(x)
    if mp.isinf(x):
        return "inf" if x > 0 else "-inf"
    s = mp.nstr(x, 12, min_fixed=-6, max_fixed=8, strip_zeros=True)
    if F(s) == x:
        return s[:-2] if s.endswith(".0") else s
    man, exp = int(x.man), int(x.exp)
    return "%s0x%xp%d" % ("-" if x < 0 else "", abs(man), exp)


def right(x):
    return mp.nstr(F(x), 42, min_fixed=-3, max_fixed=3)


def both(xs):
    return [s * x for x in xs for s in (1, -1)]


def q(*xs):
    """numbers from their digits, rounded to double"""
    return [F(float(x)) for x in xs]


def log_gamma(x):
    return mp.log(abs(mp.gamma(x))) if abs(x) < 10**6 else mp.loggamma(x).real


tiny = [two**-70, two**-30 * 3]
near1 = [1 + two**-60, 1 - two**-60, 1 + two**-20, 1 - two**-20]
some = q("0.0625", "0.25", "0.3125", "0.5", "0.75", "0.9375", 1, "1.25", "1.5", 2, "2.75", 3, "3.375", 5, "7.25", 10, "17.5", 32)
large = q(100, "125.125", 1000, "11000.5")
huge = [two**100, two**5000 * 3, two**16380]

reals = {
    "expl": (mp.exp, both(tiny + some + large) + q("11356.5", "-11354.5")),
    "expm1l": (mp.expm1, both(tiny + some) + large + q(-60, -100)),
    "logl": (mp.log, tiny + near1 + some + large + huge + [two**-16000]),
    "log2l": (lambda x: mp.log(x) / mp.log(2), tiny + near1 + some + large + huge + [two**-16000]),
    "log10l": (mp.log10, tiny + near1 + some + large + huge + [two**-16000, F(10) ** 27]),
    "log1pl": (mp.log1p, both(tiny + some[:6]) + some[6:] + large + huge + [two**-60 - 1]),
    "sinhl": (mp.sinh, both(tiny + some + large + q("11357.0625"))),
    "coshl": (mp.cosh, both(tiny + some + large + q("11357.0625"))),
    "tanhl": (mp.tanh, both(tiny + some + q(40, 60) + large)),
    "asinhl": (mp.asinh, both(tiny + some + large + huge)),
    "acoshl": (mp.acosh, near1[::2] + some[6:] + large + huge),
    "erfl": (mp.erf, both(tiny + some + q(4, 6, 8))),
    "erfcl": (mp.erfc, both(tiny + some) + q(4, "5.4375", "5.5625", 6, "7.9375", "8.0625", 9, 13, 50, 100, "106.5")),
    "tgammal": (mp.gamma, both(tiny + some[:6] + q("1.25", "1.5", "2.75", "3.375", "7.25", "17.5", "33.0625")) + near1
                + q(1, 2, 3, 6, 25, 100, "500.5", 1000, "1755.25", "-100.5", "-101.5", "-1000.25", "-1752.5") + [two**-16000]),
    "lgammal": (log_gamma, both(tiny + some[:6] + q("1.25", "1.5", "2.75", "3.375", "7.25", "17.5", "33.0625")) + near1
                + [1 + x for x in near1] + [1 + two**-41, 1 - two**-39, 2 + two**-41, 2 - two**-39]
                + q(3, 6, 25, 100, 1000, 100000, "-1000.25", "-100000.5", "-2.4570247382208005", "-2.7476826467274127", "-3.1435808883499798")
                + huge + [-(two**50) - F("0.5"), two**-16000, -(two**-16000)]),
}
powers = [(a, b) for a in (tiny + near1 + some + large)[::2] for b in both(some)[::3] + q(100, "-125.125")]
powers += [(F(3), F(10001)), (F(10), F(4932)), (F(10), F(-4931)), (1 + two**-60, two**70), (F(-2), F(3)), (F("-1.5"), F(-4))]


plane = [(F(a), F(b)) for a, b in [
    (1, -2), (-2, "0.5"), ("0.5", "1.5"), ("-0.25", "-0.75"), (3, 4), (-10, "3.5"), (100, 1), (-100, "1.5"), (1, 100), (6000, 1), (1, -6000),
    (-6000, -2), ("0.99609375", "0.0625"), ("0.0625", "0.99609375"), ("0.6", "0.8"), (-3, 3), ("0.3125", 0), ("-0.75", 0), (2, 0), (-2, 0), (0, "0.5"),
    (0, "-0.75"), (0, 2), (0, -3), (-2, 1), (-3, -1)]]
plane = [(F(float(a)), F(float(b))) for a, b in plane]
plane += [(two**-30, F("0.5")), (F(1), two**-30), (F(1), two**-70), (two**-70, F(1)), (two**-40, two**-50), (1 + two**-40, -(two**-45)), (F(float(mp.pi / 2)), two**-60)]
far_out = [(two**100, two**90 * 3), (-(two**9000), two**8990), (two**-9000, -(two**-9010) * 3), (F(3), two**9000), (-(two**300) * 3, -(two**300)), (-(two**9000), F(3)), (-(two**-70), F(1))]
grows = q("11356.75", "-11357.25")
planes = {
    "cexpl": (mp.exp, plane + [(g, F(2)) for g in grows] + [(F(1), two**100), (F(-2), -(two**900))]), "csinhl": (mp.sinh, plane + [(g, F(2)) for g in grows]),
    "ccoshl": (mp.cosh, plane + [(g, F(2)) for g in grows]), "ctanhl": (mp.tanh, plane + [(F(1), F(float(mp.pi / 2)))]),
    "clogl": (mp.log, plane + far_out), "csqrtl": (mp.sqrt, plane + far_out), "catanl": (mp.atan, plane + far_out),
    "casinl": (mp.asin, plane + far_out), "cacosl": (mp.acos, plane + far_out),
}
raised = [((1, 2), (2, 0)), ((1, 2), (-3, 0)), ((3, 4), ("0.5", 0)), (("0.5", "-1.5"), (2, 3)), ((-2, "0.25"), ("-1.5", -2)), ((-2, 0), ("0.5", 0)),
          ((10, 1), (300, 40)), (("0.6", "0.8"), (1000, "0.5")), ((0, 1), (0, 1)), ((0, 2), (2, 0)), ((0, "0.5"), (3, 1)), ((5, 0), (0, "2.25")), ((100, -7), (-500, 1))]


def at(f, a, b):
    """f(a + ib). on an axis it is the limit from the side of the positive zeros, for the functions with a cut there"""
    if a and b:
        # mpmath loses a tiny part next to a plain one
        plain = min(abs(a), abs(b)) > F(10) ** -100 and max(abs(a), abs(b)) < F(10) ** 100
        with mp.workdps(160 if plain else 6000):
            return f(mp.mpc(a, b))
    step = (abs(a) + abs(b)) * F(10) ** -100
    v = f(mp.mpc(a or step, b or step))
    size = abs(v) * F(10) ** -90
    return mp.mpc(v.real if abs(v.real) > size else 0, v.imag if abs(v.imag) > size else 0)


def rows():
    for name, (f, xs) in reals.items():
        for x in xs:
            yield name, x, F(0), mp.mpc(f(x))
    for a, b in powers:
        yield "powl", a, b, mp.mpc(abs(a) ** b * (-1 if a < 0 and b % 2 else 1))

    for name, (f, zs) in planes.items():
        for a, b in zs:
            yield name, a, b, at(f, a, b)


print("// generated by points.py. name, argument, value")
for name, x, y, v in rows():
    print('{"%s", "%s", "%s", "%s", "%s"},' % (name, text(x), text(y), right(v.real), right(v.imag)))
for (a, b), (c, d) in raised:
    a, b, c, d = (F(float(t)) for t in (a, b, c, d))
    v = at(lambda z: mp.exp(mp.mpc(c, d) * mp.log(z)), a, b)
    # a whole power of a point off the axes can lie on an axis
    print('{"cpowl", "%s %s", "%s %s", "%s", "%s"},' % (text(a), text(b), text(c), text(d), right(v.real), right(v.imag)))
