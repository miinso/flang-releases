#!/usr/bin/env python3
"""same fortran programs, two flang builds: what differs?

usage: rtdiff.py <out.json> <jobs> <name>=<flang>,<runtime.a> <name>=<flang>,<runtime.a> [-- <dir under gfortran> ...]
compiles every 'run' test of llvm-test-suite/Fortran/gfortran with each build, links with gcc, runs it
in a directory of its own, and lists the tests whose outcome is not the same.
"""
import concurrent.futures as cf
import json
import os
import platform
import re
import shutil
import signal
import subprocess
import sys
import tempfile

ROOT = os.path.expanduser(os.environ.get("SUITE", "~/rtdiff/suite") + "/Fortran/gfortran")
MAC = platform.system() == "Darwin"
ARCH = "aarch64" if platform.machine() in ("arm64", "aarch64") else "x86_64"
SHM = "/dev/shm" if os.path.isdir("/dev/shm") else None
CC = os.environ.get("CC", "cc")
LIBS = ["-lm", "-lc++"] if MAC else ["-lm", "-lstdc++", "-lpthread"]
DEFAULT = ["regression", "regression/ieee", "regression/c-interop", "regression/debug", "regression/vect",
           "regression/f202y", "regression/g77", "torture/execute"]
DROP = re.compile(r"^(-fdump|-save-temps|--save-temps|-W|-w$|-pedantic|-std=|-fcoarray|-fopenmp|-fopenacc|-fcheck|-g|-m|-static|-lgfortran|-fsanitize|-flto|-ftree|-fno-tree|-fdec|-fbacktrace|-finline|-fno-inline|-floop|-fgraphite|-fipa|-fno-ipa)")


def tests(dirs):
    for d in dirs:
        for line in open(os.path.join(ROOT, d, "tests.cmake")):
            if not line.startswith("run;"):
                continue
            kind, sources, xfail, options, on, off = (line.rstrip("\n").split(";") + [""] * 6)[:6]
            if on and ARCH not in on:
                continue
            opts = [o for o in options.split() if not DROP.match(o)]
            yield d, sources.split(), opts, xfail


def run(cmd, cwd, timeout, env=None):
    p = subprocess.Popen(cmd, cwd=cwd, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                         start_new_session=True, env=env)
    try:
        out, _ = p.communicate(timeout=timeout)
        return p.returncode, out
    except subprocess.TimeoutExpired:
        os.killpg(p.pid, signal.SIGKILL)
        p.communicate()
        return "timeout", b""


def one(build, test):
    name, (flang, rt) = build
    d, sources, opts, _ = test
    src = os.path.join(ROOT, d)
    tmp = os.path.realpath(tempfile.mkdtemp(prefix="rtd_", dir=SHM))
    env = dict(os.environ, LC_ALL="C", HOME=tmp, NO_COLOR="1")
    try:
        objs = []
        inc = os.path.join(os.path.dirname(os.path.dirname(flang)), "include", "flang")
        # c first and the main fortran file last: the list has the main file first, the rest in order
        for s in sources[1:] + sources[:1]:
            o = os.path.join(tmp, re.sub(r"\W", "_", s) + ".o")
            if s.endswith((".c", ".cc")):
                rc, out = run([CC, "-w", "-c", "-I", inc, "-I", src, os.path.join(src, s), "-o", o], tmp, 60, env)
            else:
                rc, out = run([flang, "-c", *opts, "-I", src, os.path.join(src, s), "-o", o], tmp, 120, env)
            if rc != 0:
                return "compile", clean(out, tmp)
            objs.append(o)
        rc, out = run([CC, *objs, rt, *LIBS, "-o", "t.exe"], tmp, 60, env)
        if rc != 0:
            return "link", clean(out, tmp)
        rc, out = run(["./t.exe"], tmp, 20, env)
        return "exit %s" % rc, clean(out, tmp)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


def clean(out, tmp):
    s = out.decode("latin-1").replace(tmp, "TMP")
    s = re.sub(r"/[\w/.-]*/rtd_\w+", "TMP", s)
    s = re.sub(r"0x[0-9a-f]+", "ADDR", s)
    return s[:4000]


def main():
    a = sys.argv[1:]
    dirs = DEFAULT
    if "--" in a:
        i = a.index("--")
        a, dirs = a[:i], a[i + 1:]
    out, jobs = a[0], int(a[1])
    builds = [(b.split("=", 1)[0], b.split("=", 1)[1].split(",")) for b in a[2:]]
    todo = list(tests(dirs))
    print("%d tests, builds: %s" % (len(todo), ", ".join(n for n, _ in builds)), flush=True)
    rows = []
    with cf.ThreadPoolExecutor(jobs) as ex:
        futs = {ex.submit(lambda t=t: [one(b, t) for b in builds]): t for t in todo}
        for n, f in enumerate(cf.as_completed(futs), 1):
            t = futs[f]
            rows.append({"test": t[0] + "/" + t[1][0], "opts": t[2], "res": f.result()})
            if n % 500 == 0:
                print("  %d done" % n, flush=True)
    rows.sort(key=lambda r: r["test"])
    json.dump({"builds": [n for n, _ in builds], "rows": rows}, open(out, "w"), indent=0)
    tally = {}
    for r in rows:
        key = " | ".join(x[0] for x in r["res"])
        tally[key] = tally.get(key, 0) + 1
    for k, v in sorted(tally.items(), key=lambda kv: -kv[1]):
        print("%6d  %s" % (v, k))
    print("== different result")
    for r in rows:
        kinds = {x[0] for x in r["res"]}
        if len(kinds) > 1:
            print(r["test"], [x[0] for x in r["res"]])
            for x in r["res"]:
                print("     ", x[0], "|", x[1].strip().replace("\n", " // ")[:220])
    print("== same result, other output")
    for r in rows:
        if len({x[0] for x in r["res"]}) == 1 and r["res"][0][0].startswith("exit") and len({x[1] for x in r["res"]}) > 1:
            print(r["test"], r["res"][0][0])
            for x in r["res"]:
                print("      |", x[1].strip().replace("\n", " // ")[:220])


main()
