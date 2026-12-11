"""L11 check: reproduces every count and every set of possible outputs in lista-L11.

Processes are modelled, not run (fork does not exist on Windows): a program is a list of
operations, fork duplicates the remaining operations together with the stdio buffer, and
the possible outputs are the topological sorts of the process graph.
Run: python Listas/check/L11-check.py   (deterministic, no seeds needed)
"""
from itertools import permutations


def count_lines(ops, buffered, buf=0):
    """Lines printed by `ops` run in one process plus all its descendants.

    ops: 'F' (fork) or 'P' (printf of one line). buffered=False: line-buffered terminal,
    each P is written at once. buffered=True: stdout is a file, the buffer (buf lines) is
    copied by fork and written at exit.
    """
    out = 0
    for i, op in enumerate(ops):
        if op == 'F':
            out += count_lines(ops[i + 1:], buffered, buf)   # the child runs the rest
        elif buffered:
            buf += 1
        else:
            out += 1
    return out + (buf if buffered else 0)


def topo_sorts(nodes, edges):
    """All linear orders of `nodes` respecting `edges` (list of (before, after))."""
    preds = {n: {a for a, b in edges if b == n} for n in nodes}
    res = []

    def rec(done, order):
        if len(order) == len(nodes):
            res.append(tuple(order))
            return
        for n in nodes:
            if n not in done and preds[n] <= done:
                rec(done | {n}, order + [n])
    rec(frozenset(), [])
    return res


def interleavings(seqs):
    """All merges of the strings in seqs that keep each string's own order."""
    if all(not s for s in seqs):
        return {""}
    out = set()
    for i, s in enumerate(seqs):
        if s:
            rest = seqs[:i] + [s[1:]] + seqs[i + 1:]
            out |= {s[0] + t for t in interleavings(rest)}
    return out


# Q1 (CS:APP 8.2): post-decrement / post-increment, a = 9
a_child = 9
p1 = a_child; a_child -= 1
p2c = a_child; a_child += 1
a_parent = 9
p2p = a_parent
assert (p1, p2c, p2p) == (9, 8, 9)
print("Q1  child: p1: a=%d, p2: a=%d ; parent: p2: a=%d" % (p1, p2c, p2p))

# Q2 (CS:APP 8.12): try(){Fork; printf; Fork} ; main: try(); Fork; printf
prog = ['F', 'P', 'F', 'F', 'P']
assert count_lines(prog, buffered=False) == 10
assert count_lines(prog, buffered=True) == 16
print("Q2  'Example' lines: terminal 10, redirected to a file 16")

# Q4 (CS:APP 8.4 / 8.17)
nodes = ['Start', 'P0', 'C1', 'CChild', 'CStop', 'P2', 'PStop']
edges = [('Start', 'P0'), ('Start', 'C1'), ('C1', 'CChild'), ('CChild', 'CStop'),
         ('P0', 'P2'), ('CStop', 'P2'),            # waitpid returns after the child exits
         ('P2', 'PStop')]
label = {'Start': 'Start', 'P0': '0', 'C1': '1', 'CChild': 'Child', 'CStop': 'Stop',
         'P2': '2', 'PStop': 'Stop'}
outs = sorted({tuple(label[n] for n in o) for o in topo_sorts(nodes, edges)})
assert len(nodes) == 7 and len(outs) == 4
assert ('Start', '0', '1', 'Child', 'Stop', '2', 'Stop') in outs
for o in outs:
    print("Q4  " + ", ".join(o))
# with stdout redirected, "Start" is in the buffer at the fork and is printed twice
assert count_lines(['P', 'F'], buffered=True) == 2

# Q8 (CS:APP 8.8): parent prints counter=2, child prints --counter, parent prints ++counter
counter = 2
assert "%d%d%d" % (counter, counter - 1, counter + 1) == "213"
print("Q8  output 213")

# Q11 (CS:APP 8.18): P "1", C2 "0", C1 "1"+"2" (atexit), C3 "0"+"2" (inherits atexit)
possible = interleavings(["1", "0", "12", "02"])
from math import factorial
schedules = factorial(6) // (factorial(2) * factorial(2))   # merges of lengths 1, 1, 2, 2
assert schedules == 180 and len(possible) == 50             # 180 schedules, 50 distinct strings
cands = {'A': '112002', 'B': '211020', 'C': '102120', 'D': '122001', 'E': '100212'}
ok = sorted(k for k, v in cands.items() if v in possible)
assert ok == ['A', 'C', 'E'], ok
print("Q11 possible: %s (of %d distinct outputs)" % (", ".join(ok), len(possible)))
print("all L11 checks passed")
