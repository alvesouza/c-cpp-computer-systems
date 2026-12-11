"""CS:APP 3e HW 7.10: brute-force the shortest gcc command lines that link (p.o exactly once).

Run from Listas/check/L07/p710 with MSYS2 gcc first on PATH. Prints, per scenario, the minimal length
and every command line of that length that links AND runs with exit status 0.
Variant B2 puts x2 in the same member as x1 (one-member libx.a) to show the answer depends on members.
"""
import itertools, os, subprocess, sys

def sh(*a, cwd):
    return subprocess.run(a, cwd=cwd, capture_output=True, text=True).returncode

def build(d, libs):
    for f in os.listdir(d):
        if f.endswith(".c"):
            assert sh("gcc", "-c", "-O0", f, cwd=d) == 0, f
    for lib, members in libs.items():
        if os.path.exists(os.path.join(d, lib)):
            os.remove(os.path.join(d, lib))
        assert sh("ar", "rcs", lib, *members, cwd=d) == 0

def shortest(d, inputs):
    libs = [i for i in inputs if i != "p.o"]
    for n in range(1, 7):
        ok = []
        for pos in range(n):
            for rest in itertools.product(libs, repeat=n - 1):
                cmd = list(rest[:pos]) + ["p.o"] + list(rest[pos:])
                if sh("gcc", "-o", "t.exe", *cmd, cwd=d) == 0 and sh(os.path.join(d, "t.exe"), cwd=d) == 0:
                    ok.append(" ".join(cmd))
        if ok:
            return n, ok
    return None, []

scen = {
    "A": ("A", {"libx.a": ["x1.o"]}),
    "B": ("B", {"libx.a": ["x1.o", "x2.o"], "liby.a": ["y1.o"]}),
    "B2": ("B", {"libx.a": ["x12.o"], "liby.a": ["y1.o"]}),
    "C": ("C", {"libx.a": ["x1.o", "x2.o"], "liby.a": ["y1.o"], "libz.a": ["z.o"]}),
}
here = os.path.dirname(os.path.abspath(__file__))
expect = {"A": (2, "p.o libx.a"), "B": (4, "p.o libx.a liby.a libx.a"),
          "B2": (3, "p.o libx.a liby.a"), "C": (5, "p.o libx.a liby.a libx.a libz.a")}
for name, (sub, libs) in scen.items():
    d = os.path.join(here, sub)
    if name == "B2":   # x1 and x2 in ONE object file
        open(os.path.join(d, "x12.c"), "w").write(open(os.path.join(d, "x1.c")).read() + open(os.path.join(d, "x2.c")).read())
    build(d, libs)
    n, ok = shortest(d, ["p.o"] + list(libs))
    print(f"{name}: minimal length {n}: {ok}")
    assert n == expect[name][0] and expect[name][1] in ok, name
    if name == "B2":
        os.remove(os.path.join(d, "x12.c"))
print("all 7.10 checks passed")
