"""L14 check: reproduces every number and every yes/no verdict in the L14 answer key.
  - interleaving and progress-graph questions: simulated instruction by instruction;
  - deadlock questions: exhaustive search of all interleavings of the semaphore programs;
  - speedup / throughput arithmetic;
  - builds and runs the C/C++ programs in check/L14 with MSYS2 gcc/g++ 15 (winpthreads).
Deterministic (the programs use fixed seeds; their asserted outputs do not depend on timing).
Run:  python Listas/check/L14-check.py
"""
import itertools, os, subprocess
from fractions import Fraction
from pathlib import Path

# ---------------------------------------------------------------- Q1: CS:APP PP 12.7
def run_order(order):
    """order: list of (thread, instr) with instr in H L U S T. Returns rows and final cnt."""
    cnt, rdx, rows = 0, {1: None, 2: None}, []
    for t, ins in order:
        if ins == "L": rdx[t] = cnt
        elif ins == "U": rdx[t] += 1
        elif ins == "S": cnt = rdx[t]
        rows.append((t, ins + str(t), rdx[1], rdx[2], cnt))
    return rows, cnt

order = [(1, "H"), (1, "L"), (2, "H"), (2, "L"), (2, "U"), (2, "S"), (1, "U"), (1, "S"), (1, "T"), (2, "T")]
rows, cnt = run_order(order)
assert [r[4] for r in rows] == [0, 0, 0, 0, 0, 1, 1, 1, 1, 1]
assert [(r[2], r[3]) for r in rows][1:8] == [(0, None), (0, None), (0, 0), (0, 1), (0, 1), (1, 1), (1, 1)]
assert cnt == 1          # incorrect: 2 expected
print("Q1 PP12.7 final cnt =", cnt)

# ---------------------------------------------------------------- Q2: PP 12.8 and HW 12.18
def safe(traj):
    """Unsafe iff at some point both threads have completed L but not yet S (inside the unsafe region)."""
    done = {1: set(), 2: set()}
    for step in traj.split(", "):
        ins, t = step[0], int(step[1])
        done[t].add(ins)
        inside = [("L" in done[k]) and ("S" not in done[k]) for k in (1, 2)]
        if all(inside): return False
    return True

def final_cnt(traj):
    return run_order([(int(s[1]), s[0]) for s in traj.split(", ")])[1]

cases = {"12.8A": "H1, L1, U1, S1, H2, L2, U2, S2, T2, T1", "12.8B": "H2, L2, H1, L1, U1, S1, T1, U2, S2, T2",
         "12.8C": "H1, H2, L2, U2, S2, L1, U1, S1, T1, T2", "12.18A": "H2, L2, U2, H1, L1, S2, U1, S1, T1, T2",
         "12.18B": "H2, H1, L1, U1, S1, L2, T1, U2, S2, T2", "12.18C": "H1, L1, H2, L2, U2, S2, U1, S1, T1, T2"}
verdict = {k: safe(v) for k, v in cases.items()}
assert verdict == {"12.8A": True, "12.8B": False, "12.8C": True, "12.18A": False, "12.18B": True, "12.18C": False}
for k, v in cases.items():                       # unsafe <=> lost update here
    assert (final_cnt(v) == 2) == verdict[k]
print("Q2 verdicts:", verdict)

# ---------------------------------------------------------------- Q3: PP 12.11
T = {1: 16, 4: 8, 8: 4}
S = {p: Fraction(T[1], T[p]) for p in T}
E = {p: S[p] / p for p in T}
assert S == {1: 1, 4: 2, 8: 4} and E == {1: 1, 4: Fraction(1, 2), 8: Fraction(1, 2)}
print("Q3 speedups", {p: float(s) for p, s in S.items()}, "efficiencies", {p: float(e) for p, e in E.items()})

# ---------------------------------------------------------------- Q4: MOS 4e 2.17
hit, disk, pmiss = Fraction(12), Fraction(75), Fraction(1, 3)
mean_single = (1 - pmiss) * hit + pmiss * (hit + disk)
assert mean_single == 37
single_rps, multi_rps = Fraction(1000) / mean_single, Fraction(1000) / hit
assert round(float(single_rps), 2) == 27.03 and round(float(multi_rps), 2) == 83.33
# 3rd-edition numbers (15 ms, 90 ms) reproduce the 3e manual's 25 and 66 2/3 requests/s
assert 1000 / (Fraction(2, 3) * 15 + Fraction(1, 3) * 90) == 25 and Fraction(1000, 15) == Fraction(200, 3)
print(f"Q4 single-threaded {float(single_rps):.2f} req/s, multithreaded {float(multi_rps):.2f} req/s")

# ---------------------------------------------------------------- semaphore model checker
def explore(progs, init, loop=False, invariant=None):
    """All interleavings of straight-line (or looping) P/V programs. Returns the set of reachable
    deadlocked states (some thread unfinished, nobody can move) and whether invariant always held."""
    start = (tuple(0 for _ in progs), tuple(sorted(init.items())))
    seen, stack, dead, inv_ok = {start}, [start], set(), True
    while stack:
        pcs, sems = stack.pop()
        sv = dict(sems)
        if invariant and not invariant(pcs): inv_ok = False
        moved = False
        for i, prog in enumerate(progs):
            if pcs[i] == len(prog): continue
            op, s = prog[pcs[i]]
            if op == "P" and sv[s] == 0: continue
            nv = dict(sv); nv[s] += 1 if op == "V" else -1
            npc = list(pcs); npc[i] += 1
            if loop and npc[i] == len(prog): npc[i] = 0
            st = (tuple(npc), tuple(sorted(nv.items())))
            moved = True
            if st not in seen: seen.add(st); stack.append(st)
        if not moved and any(pcs[i] < len(p) for i, p in enumerate(progs)): dead.add(pcs)
    return dead, inv_ok

def prog(text):
    return [(w[0], w[2]) for w in text.split()]

# ---------------------------------------------------------------- Q6: PP 12.9 (sbuf) by simulation
def sbuf_conflicts(p, c, n, items_per_producer, with_mutex):
    """Explore sbuf_insert/sbuf_remove with the mutex P/V present or removed. Each access step touches
    shared variables; report (both-in-buffer-code reachable, conflicting access reachable)."""
    # thread program: producer = P slots, [P mutex], A(rear,slot), [V mutex], V items ; consumer symmetric
    def mk(kind):
        a, b = ("slots", "items") if kind == "prod" else ("items", "slots")
        body = [("P", a)] + ([("P", "mutex")] if with_mutex else []) + [("ACC", kind)] + \
               ([("V", "mutex")] if with_mutex else []) + [("V", b)]
        return body * items_per_producer
    total = p * items_per_producer
    assert total % c == 0
    progs = [mk("prod") for _ in range(p)] + [mk("cons")[: len(mk("cons")) // items_per_producer * (total // c)]
                                               for _ in range(c)]
    start = (tuple(0 for _ in progs), n, 0, 1, 0, 0)          # pcs, slots, items, mutex, rear, front
    seen, stack = {start}, [start]
    both_inside = conflict = False
    while stack:
        pcs, slots, items, mutex, rear, front = st = stack.pop()
        # who is "at" an access step right now (about to touch shared state)?
        at = [(i, progs[i][pcs[i]][1]) for i in range(len(progs))
              if pcs[i] < len(progs[i]) and progs[i][pcs[i]][0] == "ACC"]
        if len(at) >= 2:
            both_inside = True
            # producers touch rear and slot (rear+1)%n; consumers touch front and slot (front+1)%n
            touched = [({"rear"} if k == "prod" else {"front"}) | {("slot", ((rear if k == "prod" else front) + 1) % n)}
                       for _, k in at]
            if any(touched[x] & touched[y] for x, y in itertools.combinations(range(len(at)), 2)):
                conflict = True
        for i, pr in enumerate(progs):
            if pcs[i] == len(pr): continue
            op, arg = pr[pcs[i]]
            vals = {"slots": slots, "items": items, "mutex": mutex}
            if op == "P":
                if vals[arg] == 0: continue
                vals[arg] -= 1
            elif op == "V": vals[arg] += 1
            nr, nf = rear, front
            if op == "ACC":
                if arg == "prod": nr += 1
                else: nf += 1
            npc = list(pcs); npc[i] += 1
            ns = (tuple(npc), vals["slots"], vals["items"], vals["mutex"], nr, nf)
            if ns not in seen: seen.add(ns); stack.append(ns)
    return both_inside, conflict

q6 = {}
for label, (p, c, n) in {"A": (1, 1, 3), "B": (1, 1, 1), "C": (2, 2, 1)}.items():
    q6[label] = sbuf_conflicts(p, c, n, items_per_producer=4 if p == 1 else 2, with_mutex=False)
assert q6["A"] == (True, False)       # without mutex: producer and consumer inside together, different slots
assert q6["B"] == (False, False)      # n = 1: never two threads inside at once
assert q6["C"] == (False, False)
assert sbuf_conflicts(2, 2, 3, 2, with_mutex=False)[1] is True     # p>1, n>1: two producers collide
assert sbuf_conflicts(2, 2, 3, 2, with_mutex=True) == (False, False)
print("Q6 sbuf without mutex (both inside?, conflicting access?):", q6)

# ---------------------------------------------------------------- Q8: HW 12.30
t1, t2, t3 = prog("P(a) P(b) V(b) P(c) V(c) V(a)"), prog("P(c) P(b) V(b) V(c) P(a) V(a)"), prog("P(c) V(c) P(b) P(a) V(a) V(b)")
init = {"a": 1, "b": 1, "c": 1}
dead, _ = explore([t1, t2, t3], init)
assert dead, "12.30 as given must deadlock"
assert (3, 1, 3) in dead                     # T1 holds a waits c, T2 holds c waits b, T3 holds b waits a
t2f, t3f = prog("P(b) P(c) V(c) V(b) P(a) V(a)"), prog("P(c) V(c) P(a) P(b) V(b) V(a)")
assert not explore([t1, t2f, t3f], init)[0]
print("Q8 HW12.30 deadlock states (pcs):", sorted(dead), "-> after reordering: none")

# ---------------------------------------------------------------- Q9: MOS 2.51 dining philosophers
def philosophers(n, rule):
    progs = []
    for i in range(n):
        left, right = f"f{i}", f"f{(i + 1) % n}"
        first, second = (left, right) if rule(i) else (right, left)
        progs.append([("P", first), ("P", second), ("V", second), ("V", first)])
    return explore(progs, {f"f{i}": 1 for i in range(n)}, loop=True)[0]

for n in (2, 3, 4, 5, 6):
    assert not philosophers(n, lambda i: i % 2 == 0), n           # even: left first, odd: right first
    assert philosophers(n, lambda i: True), n                      # everyone left first: deadlock
print("Q9 even/odd protocol deadlock-free for N = 2..6; all-left-first deadlocks")

# ---------------------------------------------------------------- C / C++ programs
HERE = Path(__file__).resolve().parent / "L14"
ENV = dict(os.environ, PATH=r"D:\Programas\msys64\mingw64\bin;" + os.environ["PATH"])

def build_run(src, cmd):
    exe = HERE / (Path(src).stem + ".exe")
    subprocess.run(cmd + [src, "-o", exe.name], cwd=HERE, env=ENV, check=True)
    r = subprocess.run([str(exe)], cwd=HERE, env=ENV, capture_output=True, text=True, timeout=300)
    print(f"===== {src}\n{r.stdout}{r.stderr}", end="")
    assert r.returncode == 0, (src, r.returncode)
    return r.stdout

out = build_run("q5_join_self.c", ["gcc", "-std=c17", "-O2", "-Wall", "-Wextra", "-pthread"])
assert "returned 36 (Resource deadlock avoided); EDEADLK = 36" in out
assert "join_unless_self(self) = 36, join_unless_self(peer) = 0" in out
out = build_run("q10_rw_readers.c", ["gcc", "-std=c17", "-O2", "-Wall", "-Wextra", "-pthread"])
assert "reads=120000 writes=60000 shared_value=60000 (expected 60000)" in out
out = build_run("q11_range_lock.cpp", ["g++", "-std=c++20", "-O2", "-Wall", "-Wextra", "-pthread"])   # deck frame
assert "every byte matches its expected count: yes" in out
out = build_run("q11_hoh_list.c", ["gcc", "-std=c17", "-O2", "-Wall", "-Wextra", "-pthread"])
assert "every lookup returned the expected result: yes" in out
# Q11 throughput from the first observed run (RESULTS-q11.txt): lookups per second = T * 20000 / time
obs = {"single": {1: 0.120, 2: 0.437, 4: 0.757, 8: 1.775}, "hoh": {1: 0.620, 2: 0.911, 4: 1.423, 8: 4.009}}
thr = {k: {T: T * 20000 / t / 1e3 for T, t in v.items()} for k, v in obs.items()}   # thousands per second
assert [round(thr["single"][T]) for T in (1, 2, 4, 8)] == [167, 92, 106, 90], thr
assert [round(thr["hoh"][T]) for T in (1, 2, 4, 8)] == [32, 44, 56, 40], thr
assert all(thr["single"][T] > thr["hoh"][T] for T in (1, 2, 4, 8))
assert round(thr["single"][1] / thr["hoh"][1], 1) == 5.2
assert round(0.325 / 0.092, 1) == 3.5                          # third run, T = 1: hoh / single time
for exe in HERE.glob("*.exe"):
    try: exe.unlink()
    except OSError: pass
print("L14 checks: all assertions passed")
