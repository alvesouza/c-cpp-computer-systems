"""L06 check: reproduces every answer of lista-L06-procedures-stack-security.tex.

Run: python Listas/check/L06-check.py   (needs MSYS2 MinGW-w64 gcc/g++ 15; deterministic)
"""
import os, pathlib, re, subprocess, tempfile

HERE = pathlib.Path(__file__).resolve().parent / "L06"
os.environ["PATH"] = r"D:\Programas\msys64\mingw64\bin" + os.pathsep + os.environ["PATH"]
tmp = pathlib.Path(tempfile.mkdtemp(prefix="l06-"))


def run(*cmd, cwd=None):
    p = subprocess.run(cmd, cwd=cwd, capture_output=True, text=True)
    assert p.returncode == 0, (cmd, p.stdout, p.stderr)
    return p.stdout


def asm_of(src, fn, *flags, cpp=False):
    (tmp / ("x.cpp" if cpp else "x.c")).write_text(src)
    s = run("g++" if cpp else "gcc", "-O1", "-mabi=sysv", *flags, "-S", "-fno-asynchronous-unwind-tables",
            "-fno-inline", "-o", "-", "x.cpp" if cpp else "x.c", cwd=tmp)
    blk = s.split(fn + ":\n")[1]
    blk = re.split(r"\n\s*\.(?:globl|def|section|seh_endproc)", blk)[0]
    return [" ".join(l.split()) for l in blk.strip().splitlines() if not l.strip().startswith(".")]


# ---- Q1: Practice Problem 3.32 -- trace first(10) -> last(9, 11) ----
RSP0, M2, F4 = 0x7fffffffe820, 0x400565, 0x400555
x = 10
rsi = x + 1; rdi = x - 1                       # F1, F2
rax_l2 = rdi; rax_l3 = rdi * rsi               # L1 copies u; L2 multiplies
rows = {"F1": (10, None, None, RSP0 - 8, M2), "F2": (10, 11, None, RSP0 - 8, M2),
        "F3": (9, 11, None, RSP0 - 8, M2), "L1": (9, 11, None, RSP0 - 16, F4),
        "L2": (9, 11, 9, RSP0 - 16, F4), "L3": (9, 11, 99, RSP0 - 16, F4),
        "F4": (9, 11, 99, RSP0 - 8, M2), "M2": (9, 11, 99, RSP0, None)}
assert (rdi, rsi, rax_l2, rax_l3) == (9, 11, 9, 99)
assert hex(RSP0 - 8) == "0x7fffffffe818" and hex(RSP0 - 16) == "0x7fffffffe810"
print("Q1 (PP 3.32): last(9, 11) = 99; %rsp e818 in first, e810 in last")

# ---- Q2: Practice Problem 3.33 -- both prototypes give the book's listing ----
src = ("int procprob(int a, short b, long long *u, char *v)"
       " { *u += a; *v += b; return sizeof(a) + sizeof(b); }\n")
book = ["movslq %edi, %rdi", "addq %rdi, (%rdx)", "addb %sil, (%rcx)", "movl $6, %eax", "ret"]
assert asm_of(src, "procprob") == book, asm_of(src, "procprob")
src2 = ("int procprob(int b, short a, long long *v, char *u)"
        " { *u += a; *v += b; return sizeof(a) + sizeof(b); }\n")
alt = asm_of(src2, "procprob")
assert sorted(alt) == sorted(book), alt            # same instructions; gcc orders the adds differently
print("Q2 (PP 3.33): (int a, short b, long *u, char *v) -> book listing; swapped variant ->", alt)

# ---- Q4/Q5 + Q10 runtime: book assembly vs C, vtable layout ----
run("gcc", "-O1", "-Wall", "-Wextra", "asm_vs_c.c", "book_asm.s", "-o", str(tmp / "a.exe"), cwd=HERE)
out = run(str(tmp / "a.exe")); print(out, end="")
assert "rfun(100) = 132" in out and "MISMATCH" not in out
p = subprocess.run(["as", "-o", str(tmp / "b.o")], input="  .text\n  movw -10(%rdx,%rcx,12),%ax\n",
                   capture_output=True, text=True)
assert p.returncode != 0 and "expecting scale factor of 1, 2, 4, or 8: got `12'" in p.stderr
print("Q5 (PP 3.37): book's movw -10(%rdx,%rcx,12),%ax rejected by as:", p.stderr.strip().splitlines()[-1])

# ---- Q6: Practice Problem 3.52 -- argument registers seen at the call site ----
calls = """
extern double g1(double a, long long b, float c, int d);
extern double g2(int a, double *b, float *c, long long d);
extern double g3(double *a, double b, int c, float d);
extern double g4(float a, int *b, float c, double d);
double c1(void){ return g1(1.5, 2, 3.5f, 4); }
double c2(double *b, float *c){ return g2(1, b, c, 4); }
double c3(double *a){ return g3(a, 2.5, 3, 4.5f); }
double c4(int *b){ return g4(1.5f, b, 3.5f, 4.5); }
"""
want = {"c1": {"movsd .LC0(%rip), %xmm0", "movl $2, %edi", "movss .LC1(%rip), %xmm1", "movl $4, %esi"},
        "c2": {"movl $1, %edi", "movq %rdi, %rsi", "movq %rsi, %rdx", "movl $4, %ecx"},
        "c3": {"movsd .LC2(%rip), %xmm0", "movl $3, %esi", "movss .LC3(%rip), %xmm1"},
        "c4": {"movss .LC5(%rip), %xmm0", "movss .LC1(%rip), %xmm1", "movsd .LC4(%rip), %xmm2"}}
for fn, w in want.items():
    got = set(asm_of(calls, fn))
    assert w <= got, (fn, got)
    assert not any("%rdi" in l for l in asm_of(calls, fn) if fn == "c4"), "g4: b must stay in %rdi"
(tmp / "w.c").write_text(calls)                   # Windows x64 ABI: position decides the register
win = run("gcc", "-O1", "-S", "-fno-asynchronous-unwind-tables", "-o", "-", "w.c", cwd=tmp).split("c1:")[1].split("call")[0]
assert all(s in win for s in ("%xmm0", "$2, %edx", "%xmm2", "$4, %r9d")), win
print("Q6 (PP 3.52): register assignments confirmed at the call sites of g1..g4; Windows g1: xmm0, rdx, xmm2, r9")

# ---- Q7: Practice Problem 3.46 -- bytes written by gets ----
ret, rbx = 0x400776, 0x0123456789ABCDEF
stack = bytearray(16) + rbx.to_bytes(8, "little") + ret.to_bytes(8, "little")  # buf = %rsp
s = b"0123456789012345678901234" + b"\0"
stack[:len(s)] = s
new_rbx = int.from_bytes(stack[16:24], "little"); new_ret = int.from_bytes(stack[24:32], "little")
assert new_rbx == 0x3332313039383736 and new_ret == 0x400034, (hex(new_rbx), hex(new_ret))
words = [stack[i:i + 8][::-1].hex(" ").upper() for i in (24, 16, 8, 0)]
assert words == ["00 00 00 00 00 40 00 34", "33 32 31 30 39 38 37 36",
                 "35 34 33 32 31 30 39 38", "37 36 35 34 33 32 31 30"], words
print("Q7 (PP 3.46): return to", hex(new_ret), "; %rbx =", hex(new_rbx))

# ---- Q8: Practice Problem 3.48 -- the same layout rule on MinGW (guard in __stack_chk_guard) ----
src = r"""
#include <stdio.h>
#include <string.h>
int len(char *s) { return strlen(s); }
void iptoa(char *s, long long *p) { long long val = *p; sprintf(s, "%lld", val); }
int intlen(long long x) { long long v; char buf[12]; v = x; iptoa(buf, &v); return len(buf); }
"""
plain = asm_of(src, "intlen")
prot = asm_of(src, "intlen", "-fstack-protector-strong")
assert plain[:5] == ["pushq %rbx", "subq $32, %rsp", "movq %rdi, 24(%rsp)", "leaq 24(%rsp), %rsi",
                     "leaq 12(%rsp), %rbx"], plain
assert prot[:9] == ["pushq %rbx", "subq $32, %rsp", "movq .refptr.__stack_chk_guard(%rip), %rcx",
                    "movq (%rcx), %rax", "movq %rax, 24(%rsp)", "xorl %eax, %eax",
                    "movq %rdi, (%rsp)", "movq %rsp, %rsi", "leaq 12(%rsp), %rbx"], prot
print("Q8 (PP 3.48, MinGW gcc 15 -O1 sysv): plain v@24 buf@12; protected canary@24 buf@12 v@0")

# ---- Q9: Practice Problem 3.49 -- vframe allocation arithmetic ----
def vframe(n, s1):
    s2 = s1 - ((8 * n + 22) & -16)
    p = ((s2 + 7) >> 3) << 3
    return s2, p, s1 - (p + 8 * n), p - s2

assert vframe(5, 2065) == (2017, 2024, 1, 7)
assert vframe(6, 2064) == (2000, 2000, 16, 0)
for n in range(1, 200):                          # properties claimed in part D
    for s1 in range(4096, 4096 + 32):
        s2, p, e1, e2 = vframe(n, s1)
        assert (s1 - s2) % 16 == 0 and p % 8 == 0 and 0 <= e2 <= 7 and e1 >= 0 and p + 8 * n <= s1
print("Q9 (PP 3.49): n=5 ->", vframe(5, 2065), "; n=6 ->", vframe(6, 2064))

# ---- Q10 (original): vptr at offset 0, g() in slot 3 ----
run("g++", "-std=c++20", "-O2", "-Wall", "-Wextra", "vtable.cpp", "-o", str(tmp / "vt.exe"), cwd=HERE)
out = run(str(tmp / "vt.exe")); print(out, end="")
assert "sizeof(Base) = 16, x at offset 8" in out and "Derived vtable: slot2() = 10, slot3() = 20" in out
s = run("g++", "-std=c++20", "-O2", "-mabi=sysv", "-S", "-fno-asynchronous-unwind-tables",
        "vtable.cpp", "-o", "-", cwd=HERE)
body = s.split("_Z6call_gPK4Base:\n")[1].split("\n\t.")[0]
assert [" ".join(l.split()) for l in body.strip().splitlines()] == ["movq (%rdi), %rax", "jmp *24(%rax)"], body
print("Q10 (original): call_g -> movq (%rdi), %rax ; jmp *24(%rax)")
print("ALL L06 CHECKS PASSED")
