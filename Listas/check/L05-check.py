"""L05 check: reproduces every answer of lista-L05-x86-64-basics.tex.

Run from anywhere:  python Listas/check/L05-check.py
Needs MSYS2 MinGW-w64 gcc/as/objdump 15 (D:/Programas/msys64/mingw64/bin, put first on PATH
here). Deterministic: no randomness except the fixed-seed generator inside L05/asm_vs_c.c.
"""
import os, pathlib, re, subprocess, tempfile

HERE = pathlib.Path(__file__).resolve().parent / "L05"
os.environ["PATH"] = r"D:\Programas\msys64\mingw64\bin" + os.pathsep + os.environ["PATH"]


def run(*cmd, cwd=None, ok=True):
    p = subprocess.run(cmd, cwd=cwd, capture_output=True, text=True)
    if ok:
        assert p.returncode == 0, (cmd, p.stdout, p.stderr)
    return p


tmp = pathlib.Path(tempfile.mkdtemp(prefix="l05-"))

# ---- Q1: Practice Problem 3.3 -- which lines does GNU as reject, and with what message? ----
lines = {
    "movb $0xF, (%ebx)": None,  # accepted in 64-bit mode (0x67 address-size prefix)
    "movl %rax, (%rsp)": "incorrect register `%rax' used with `l' suffix",
    "movw (%rax),4(%rsp)": "operand type mismatch for `mov'",
    "movb %al,%sl": "bad register name `%sl'",
    "movq %rax,$0x123": "operand type mismatch for `movq'",
    "movl %eax,%rdx": "operand type mismatch for `mov'",
    "movb %si, 8(%rbp)": "`%si' not allowed with `movb'",
}
for line, msg in lines.items():
    (tmp / "l.s").write_text(f"  .text\n  {line}\n")
    p = run("as", "l.s", "-o", "l.o", cwd=tmp, ok=False)
    if msg is None:
        assert p.returncode == 0, line
        dis = run("objdump", "-d", "l.o", cwd=tmp).stdout
        assert "67 c6 03 0f" in dis, dis
    else:
        assert p.returncode != 0 and msg in p.stderr, (line, p.stderr)
print("Q1 (PP 3.3): 6 of 7 lines rejected by as; movb $0xF,(%ebx) assembles to 67 c6 03 0f")

# ---- Q3: Practice Problem 3.8 -- simulate each instruction from the same initial state ----
def pp38():
    out = []
    for ins in range(6):
        mem = {0x100: 0xFF, 0x108: 0xAB, 0x110: 0x13, 0x118: 0x11}
        r = {"rax": 0x100, "rcx": 0x1, "rdx": 0x3}
        if ins == 0: mem[r["rax"]] += r["rcx"]; out.append((hex(r["rax"]), mem[0x100]))
        if ins == 1: a = r["rax"] + 8; mem[a] -= r["rdx"]; out.append((hex(a), mem[a]))
        if ins == 2: a = r["rax"] + 8 * r["rdx"]; mem[a] *= 16; out.append((hex(a), mem[a]))
        if ins == 3: a = r["rax"] + 16; mem[a] += 1; out.append((hex(a), mem[a]))
        if ins == 4: r["rcx"] -= 1; out.append(("%rcx", r["rcx"]))
        if ins == 5: r["rax"] -= r["rdx"]; out.append(("%rax", r["rax"]))
    return out

assert pp38() == [("0x100", 0x100), ("0x108", 0xA8), ("0x118", 0x110),
                  ("0x110", 0x14), ("%rcx", 0x0), ("%rax", 0xFD)]
print("Q3 (PP 3.8):", [(d, hex(v)) for d, v in pp38()])

# ---- Q4: Practice Problem 3.11 -- encoding lengths ----
(tmp / "e.s").write_text("  .text\n  xorq %rcx,%rcx\n  movq $0,%rcx\n  xorl %ecx,%ecx\n  movl $0,%ecx\n")
run("as", "e.s", "-o", "e.o", cwd=tmp)
dis = run("objdump", "-d", "e.o", cwd=tmp).stdout
enc = [len(m.group(1).split()) for m in re.finditer(r"^\s+[0-9a-f]+:\t((?:[0-9a-f]{2} )+)", dis, re.M)][:4]
assert enc == [3, 7, 2, 5], enc
print("Q4 (PP 3.11): bytes xorq/movq/xorl/movl =", enc)

# ---- Q6: Practice Problem 3.30 -- jump-table index -> case label ----
table = [".L9", ".L5", ".L6", ".L7", ".L2", ".L7", ".L8", ".L2", ".L5"]
labels = {}
for idx, dest in enumerate(table):
    if dest != ".L2":                      # .L2 is the ja target: default
        labels.setdefault(dest, []).append(idx - 2)
assert sorted(sum(labels.values(), [])) == [-2, -1, 0, 1, 3, 4, 6]
assert labels[".L5"] == [-1, 6] and labels[".L7"] == [1, 3]
print("Q6 (PP 3.30): labels", sorted(sum(labels.values(), [])), "shared:", labels[".L5"], labels[".L7"])

# ---- Q2, Q5, Q7, Q8, Q10: book assembly against the answer-key C ----
run("gcc", "-O1", "-Wall", "-Wextra", "-Wl,--image-base=0x400000", "-Wl,--disable-dynamicbase",
    "asm_vs_c.c", "book_asm.s", "-o", str(tmp / "asm_vs_c.exe"), cwd=HERE)
out = run(str(tmp / "asm_vs_c.exe")).stdout
print(out, end="")
assert "MISMATCH" not in out
assert "switch_prob(10, n), n = 59..66: 85 80 85 80 1 22575 175 85" in out
assert "A testq/setge  matches: int64 >= 0;" in out
assert "B testw/sete   matches: int16 == 0; uint16 <= 0; uint16 == 0;" in out
assert "C testb/seta   matches: int8 != 0; uint8 != 0; uint8 > 0;" in out
assert "D testl/setle  matches: int32 <= 0;" in out

# ---- Q9: Homework 3.61 -- cread_alt compiles to cmov at -O1 (System V ABI) ----
(tmp / "cread.c").write_text(
    "long long cread_alt(long long *xp) {\n"
    "    long long zero = 0;\n"
    "    long long *p = xp ? xp : &zero;\n"
    "    return *p;\n}\n")
for opt, want_cmov in (("-O1", True), ("-O2", False)):
    s = run("gcc", opt, "-mabi=sysv", "-S", "-fno-asynchronous-unwind-tables", "-o", "-", "cread.c", cwd=tmp).stdout
    body = s.split("cread_alt:")[1]
    has_cmov, has_jump = "cmove" in body, re.search(r"\bj(e|ne|mp)\b", body) is not None
    assert has_cmov == want_cmov and has_jump != want_cmov, (opt, body)
print("Q9 (HW 3.61): -O1 -> cmove, no jump; -O2 -> branch (gcc proves *p == 0 on the null path)")

# ---- Q11 (original): scale() under System V / Windows x64, AT&T / Intel ----
(tmp / "s.c").write_text("long long scale(long long x, long long y, long long z) { return x + 4 * y + 12 * z; }\n"
                         "int scale32(int x, int y, int z) { return x + 4 * y + 12 * z; }\n")
def body(*flags, fn="scale"):
    s = run("gcc", "-O2", *flags, "-S", "-fno-asynchronous-unwind-tables", "-o", "-", "s.c", cwd=tmp).stdout
    blk = s.split(fn + ":\n")[1].split("ret")[0]
    return [" ".join(l.split()) for l in blk.strip().splitlines() if not l.strip().startswith(".")]
assert body("-mabi=sysv") == ["leaq (%rdi,%rsi,4), %rax", "leaq (%rdx,%rdx,2), %rdx", "leaq (%rax,%rdx,4), %rax"]
assert body("-mabi=sysv", "-masm=intel") == ["lea rax, [rdi+rsi*4]", "lea rdx, [rdx+rdx*2]", "lea rax, [rax+rdx*4]"]
assert body() == ["leaq (%rcx,%rdx,4), %rax", "leaq (%r8,%r8,2), %rdx", "leaq (%rax,%rdx,4), %rax"]
assert body(fn="scale32") == ["leal (%rcx,%rdx,4), %eax", "leal (%r8,%r8,2), %edx", "leal (%rax,%rdx,4), %eax"]
print("Q11 (original): System V/Windows x64 and AT&T/Intel listings reproduced")
print("ALL L05 CHECKS PASSED")
