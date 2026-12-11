"""L13 check: builds every program in check/L13 with MSYS2 g++ 15, runs it, and asserts each
number quoted in the L13 answer key. Timing output (q8) is printed, never asserted.
Run from anywhere:  python Listas/check/L13-check.py
"""
import os, re, subprocess, sys
from pathlib import Path

HERE = Path(__file__).resolve().parent / "L13"
ENV = dict(os.environ, PATH=r"D:\Programas\msys64\mingw64\bin;" + os.environ["PATH"])
FLAGS = ["g++", "-std=c++20", "-O2", "-Wall", "-Wextra"]


def build_run(name, extra=(), expect_fail=False):
    exe = HERE / f"{name}.exe"
    src = name.split("@")[0] + ".cpp"
    subprocess.run(FLAGS + list(extra) + [src, "-o", exe.name], cwd=HERE, env=ENV, check=True,
                   capture_output=True)
    r = subprocess.run([str(exe)], cwd=HERE, env=ENV, capture_output=True, text=True)
    assert (r.returncode != 0) == expect_fail, (name, r.returncode, r.stderr)
    out = r.stdout + r.stderr
    print(f"===== {name}\n{out}")
    return out


def has(out, *lines):
    for ln in lines:
        assert ln in out, f"missing: {ln!r}"


o = build_run("q1_sort")
has(o, "by count: (1, 12.00) (2, 4.25) (3, 9.50) (5, 7.10) (7, 0.99)",
    "by price: (7, 0.99) (2, 4.25) (5, 7.10) (3, 9.50) (1, 12.00)", "ints: 1 2 5 9")

o = build_run("q2_macro")
has(o, "MAX(i++, j) = 6, i afterwards = 7", "max_t(i++, j) = 5, i afterwards = 6",
    "SQUARE(1 + 2) = 5; template: square_t(1 + 2) = 9", "MAX(-1, 1u) = 4294967295")

o = build_run("q4_shrink")
has(o, "after erase(begin()+10, end()): size=10 capacity=10000", "after reserve(10): size=10 capacity=10000",
    "after vector<C>(c).swap(c): size=10 capacity=10", "after vector<C>().swap(c): size=0 capacity=0",
    "shrink_to_fit: size=10 capacity=10", "clear: size=0 capacity=10")

o = build_run("q5_remove")
has(o, "remove(...,3) returned index 6", "after remove, before erase: 1 2 1 2 1 2 1 2 3  (size 9)",
    "after erase: 1 2 1 2 1 2  (size 6)", "remove_nth(.., 2): 10 20 40 50 60 70 80 90  (size 8)",
    "remove_if(.., FlagNth(3)): 10 20 40 50 70 80 90  (size 7)")

o = build_run("q6_vecbool")
has(o, "sizeof(std::vector<bool>::reference) = 16", "vector<bool>(1000).capacity() = 1024 bits")

o = build_run("q7_duplicate")
has(o, "size=3 capacity=3", "don't don't do do this this")
o = build_run("q7_duplicate@bad", ["-O0", "-D_GLIBCXX_DEBUG", "-DRUN_BAD"], expect_fail=True)
has(o, "attempt to increment a singular iterator")

o = build_run("q3_constraints")
has(o, "Sorted_vec<int> size = 2")

build_run("q8_n2_vs_n")       # timings: machine-dependent, printed only

o = build_run("q9_overhead")
for name, sz, heap, blocks in [("vector<int>", 24, 4096, 1), ("vector<int> reserved", 24, 4000, 1),
                               ("deque<int>", 80, 4240, 9), ("list<int>", 24, 24000, 1000),
                               ("forward_list<int>", 8, 16000, 1000), ("set<int>", 48, 40000, 1000),
                               ("map<int,int>", 48, 40000, 1000), ("unordered_set<int>", 56, 24872, 1001),
                               ("unordered_map<int,int>", 56, 24872, 1001)]:
    m = re.search(rf"^{re.escape(name)} +sizeof= *(\d+) heap= *(\d+) B in +(\d+) blocks", o, re.M)
    assert m and tuple(map(int, m.groups())) == (sz, heap, blocks), (name, m and m.groups())
# per-element arithmetic used in the key
assert 16 + 4 + 4 == 24 and 8 + 4 + 4 == 16 and 32 + 4 + 4 == 40 and 32 + 8 == 40
m = re.search(r"^unordered_set<int> +sizeof= *\d+ heap= *(\d+)", o, re.M)
buckets_bytes = int(m.group(1)) - 1000 * 16
assert buckets_bytes == 8872 and buckets_bytes % 8 == 0 and buckets_bytes // 8 == 1109  # 1109 buckets (prime)

o = build_run("q10_smart_lambda", ["-fno-assume-sane-operators-new-delete"])
has(o, "sizeof unique_ptr<int>                 = 8", "sizeof unique_ptr<int, void(*)(int*)>  = 16",
    "sizeof unique_ptr<int, lambda deleter> = 8", "sizeof shared_ptr<int>                 = 16",
    "sizeof weak_ptr<int>                   = 16",
    "shared_ptr<int>(new int): allocations=2 deallocations=2",
    "make_shared<int>:         allocations=1 deallocations=1",
    "after last shared_ptr: expired=1, deallocations=0", "after weak_ptr reset:  deallocations=1",
    "sizeof [n]=4 [&n]=8 []=1 [n,k,m]=12 [array<long long,4>]=32 std::function<int(int)>=32",
    "std::function holding [n]:              allocations=0",
    "std::function holding [n,k,m] (12 B):   allocations=0",
    "std::function holding [array<long long,4>]:  allocations=1")
for exe in HERE.glob("*.exe"):
    try:
        exe.unlink()
    except OSError:
        pass
print("L13 checks: all assertions passed")
