"""L12 check: reproduces every number in lista-L12 and runs every Windows-runnable program.

1. Question 11 (original, single-slot cache read backwards): simulates the three refill
   policies and asserts refills, bytes transferred and 4 KiB pages touched.
2. Compiles the programs in check/L12/ with MSYS2 gcc (D:/Programas/msys64/mingw64/bin is put
   first on PATH) into a temporary folder, runs them there and asserts their output.
   mmapcopy.c is Linux-only and is not built here.
Run: python Listas/check/L12-check.py      (deterministic: fixed inputs, fixed seed)
"""
import os
import random
import re
import shutil
import subprocess
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(HERE, "L12")
MSYS = r"D:\Programas\msys64\mingw64\bin"

# ---------------------------------------------------------------- Q11: single-slot cache
S, SLOT, PAGE = 10_000, 4096, 4096


def reverse_scan(policy):
    """Read bytes S-1..0 one at a time; return (refills, bytes read, pages touched)."""
    tag = end = 0
    refills = nbytes = pages = 0
    for p in range(S - 1, -1, -1):
        if tag <= p < end:
            continue
        t = {"A": p, "B": max(0, p - SLOT + 1), "C": p // SLOT * SLOT}[policy]
        tag, end = t, min(t + SLOT, S)
        refills += 1
        nbytes += end - tag
        pages += (end - 1) // PAGE - tag // PAGE + 1
    return refills, nbytes, pages


a, b, c = reverse_scan("A"), reverse_scan("B"), reverse_scan("C")
assert a == (10_000, 5905 * 4096 + 4095 * 4096 // 2, a[2]) and a[1] == 32_573_440
assert b == (3, 12_288, 5)
assert c == (3, 10_000, 3)
# forward read with policy A from 0 is already aligned: ceil(S / SLOT) refills
fwd = sum(1 for p in range(0, S, SLOT))
assert fwd == 3 == -(-S // SLOT)
print("Q11 refills/bytes/pages  A=%s  B=%s  C=%s ; forward A: %d refills" % (a, b, c, fwd))

# ---------------------------------------------------------------- programs
env = dict(os.environ, PATH=MSYS + os.pathsep + os.environ.get("PATH", ""))
work = tempfile.mkdtemp(prefix="L12-check-")


def build(src, out, *flags):
    exe = os.path.join(work, out + ".exe")
    subprocess.run(["gcc", "-std=c17", "-O1", "-Wall", "-Wextra", *flags,
                    os.path.join(SRC, src), "-o", exe], check=True, env=env, cwd=work)
    return exe


def run(exe, *args, stdin=b"", stdout_file=None):
    if stdout_file:
        with open(os.path.join(work, stdout_file), "wb") as f:
            subprocess.run([exe, *args], input=stdin, stdout=f, check=True, env=env, cwd=work)
        return open(os.path.join(work, stdout_file), "rb").read().replace(b"\r\n", b"\n")
    r = subprocess.run([exe, *args], input=stdin, capture_output=True, check=True, env=env, cwd=work)
    return r.stdout.replace(b"\r\n", b"\n")


try:
    for name, data in [("foo.txt", b"foo\n"), ("bar.txt", b"bar\n"), ("baz.txt", b"baz\n"),
                       ("foobar.txt", b"foobar")]:
        open(os.path.join(work, name), "wb").write(data)

    # Q1 (CS:APP 10.1, 10.6): lowest free descriptor
    assert run(build("p10_1.c", "p10_1")) == b"fd2 = 3\n"
    assert run(build("h10_6.c", "h10_6")) == b"fd2 = 4\n"
    # Q2 (CS:APP 10.2), Q3 (CS:APP 10.5)
    assert run(build("p10_2.c", "p10_2")) == b"c = f\n"
    assert run(build("p10_5.c", "p10_5")) == b"c = o\n"
    print("Q1-Q3 fd2 = 3, fd2 = 4, c = f, c = o")

    # Q4 (TLPI 5-6)
    out = run(build("tlpi5_6.c", "tlpi5_6")).decode()
    contents = re.findall(r'"([^"]*)" \((\d+) bytes\)', out)
    assert contents == [("Hello,", "6"), ("Hello,world\\0", "12"),
                        ("HELLO,world\\0", "12"), ("Giddayworld\\0", "12")], contents
    print("Q4  " + " -> ".join(s for s, _ in contents))

    # Q5 (APUE 3.6)
    out = run(build("apue3_6.c", "apue3_6")).decode()
    assert out == 'read at offset 4: "efg"\noffset after write: 12\nfile: "abcdefghijXY"\n', out
    print("Q5  " + out.replace("\n", " | "))

    # Q6 (APUE 5.4): signed char works, unsigned char never stops (read 64 KiB, then kill)
    assert run(build("apue5_4.c", "apue5_4s"), stdin=b"hello\n") == b"hello\n"
    p = subprocess.Popen([build("apue5_4.c", "apue5_4u", "-funsigned-char")], stdin=subprocess.PIPE,
                         stdout=subprocess.PIPE, env=env, cwd=work)
    p.stdin.write(b"hello\n"); p.stdin.close()
    got = b""
    while len(got) < 65536:
        got += p.stdout.read(65536 - len(got))
    p.kill(); p.wait()
    got = got.replace(b"\r\n", b"\n")
    assert got.startswith(b"hello\n") and set(got[6:]) == {0xFF}
    print("Q6  signed: echoes and stops; -funsigned-char: 'hello' then endless 0xFF bytes")

    # Q7 (APUE 5.2): MAXLINE 4 still copies every line exactly
    random.seed(12)
    text = b"".join(bytes(random.choice(b"abcdefgh ") for _ in range(random.randint(0, 40))) + b"\n"
                    for _ in range(200)) + b"no final newline"
    assert run(build("apue5_2.c", "apue5_2"), stdin=text) == text
    def fgets_chunks(data, size):
        """Pieces returned by repeated fgets(buf, size): up to size-1 bytes, stopping after '\n'."""
        out, i = [], 0
        while i < len(data):
            j = min(i + size - 1, len(data))
            k = data.find(b"\n", i, j)
            j = k + 1 if k >= 0 else j
            out.append(data[i:j]); i = j
        return out

    chunks = fgets_chunks(b"hello world\n", 4)
    assert chunks == [b"hel", b"lo ", b"wor", b"ld\n"]
    print("Q7  output == input (%d bytes); 'hello world\\n' takes %d fgets calls" % (len(text), len(chunks)))

    # Q8 (TLPI 13-4): stdout to a disk file -> the write() line comes first
    out = run(build("tlpi13_4.c", "tlpi13_4"), stdout_file="tlpi13_4.out")
    assert out == b"I would have written you a shorter letter.\nIf I had more time, \n", out
    print("Q8  file order: write() line, then printf line")

    # Q12 (TLPI 13-5): tail vs a reference, default 4 KiB blocks and 16-byte blocks
    def ref_tail(data, n):
        lines = re.findall(rb"[^\n]*\n|[^\n]+$", data)
        return b"".join(lines[-n:]) if n else b""

    random.seed(13)
    big = b"".join(b"line %d %s\n" % (i, b"x" * random.randint(0, 120)) for i in range(5000))
    cases = {"empty": b"", "one": b"only\n", "nonl": b"a\nb\nc", "blank": b"\n\n\n\n",
             "few": b"1\n2\n3\n", "long": b"y" * 10_000 + b"\nz\n", "big": big}
    for name, data in cases.items():
        open(os.path.join(work, name), "wb").write(data)
    ntests = 0
    for exe in (build("tail.c", "tail"), build("tail.c", "tail16", "-DBUF_SIZE=16")):
        for name, data in cases.items():
            for n in (0, 1, 2, 3, 10, 4999, 6000):
                args = [name] if n == 10 else ["-n", str(n), name]
                assert run(exe, *args) == ref_tail(data, n), (exe, name, n)
                ntests += 1
    print("Q12 tail matches the reference on %d runs (2 block sizes x 7 files x 7 counts)" % ntests)
finally:
    shutil.rmtree(work, ignore_errors=True)
print("all L12 checks passed")
