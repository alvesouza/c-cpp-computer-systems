// L15 (original exercise): the ABA problem in a CAS-based stack pop, replayed deterministically in
// one thread (the "other thread" steps are executed between thread 1's read and its CAS), then
// the same schedule against a tagged head (node index + modification counter in one 64-bit word).
// Build: g++ -std=c++20 -O2 -Wall -Wextra aba.cpp -o aba
#include <atomic>
#include <cstdint>
#include <cstdio>

struct Node { int value; Node *next; };

int main() {
    // ---- untagged head ----
    Node C{3, nullptr}, B{2, &C}, A{1, &B};
    std::atomic<Node *> head{&A};                       // stack: A -> B -> C

    // thread 1 starts pop(): reads old = A and old->next = B, then is preempted
    Node *old1 = head.load();
    Node *next1 = old1->next;

    // thread 2: pop() -> A, pop() -> B (B is now owned by thread 2), push(A)
    Node *a = head.load(); head.store(a->next);         // pop A   (uncontended CAS shown as store)
    Node *b = head.load(); head.store(b->next);         // pop B
    a->next = head.load(); head.store(a);               // push A: stack is A -> C

    // thread 1 resumes: CAS(head, A, B) succeeds because head == A again
    bool ok = head.compare_exchange_strong(old1, next1);
    std::printf("untagged: thread 1 CAS %s, popped %d, head is now node %d",
                ok ? "succeeded" : "failed", old1->value, head.load()->value);
    std::printf(" (B was popped by thread 2: %s)\n", head.load() == b ? "head points to a node the stack no longer owns" : "ok");

    // ---- tagged head: low 32 bits = node index (0 = null), high 32 bits = counter ----
    uint32_t nxt[4] = {0, 2, 3, 0};                     // next index per node: A=1 -> B=2 -> C=3
    auto pack = [](uint32_t idx, uint32_t tag) { return (uint64_t(tag) << 32) | idx; };
    auto idx = [](uint64_t h) { return uint32_t(h); };
    auto tag = [](uint64_t h) { return uint32_t(h >> 32); };
    std::atomic<uint64_t> th{pack(1, 0)};
    auto cas_pop = [&](uint64_t expected) {             // one CAS attempt, as in pop()
        uint64_t desired = pack(nxt[idx(expected)], tag(expected) + 1);
        return th.compare_exchange_strong(expected, desired);
    };

    uint64_t seen = th.load();                          // thread 1 reads (A, tag 0); next = B
    uint64_t h = th.load(); cas_pop(h);                 // thread 2 pops A  -> tag 1
    h = th.load(); cas_pop(h);                          // thread 2 pops B  -> tag 2
    h = th.load(); nxt[1] = idx(h);                     // thread 2 pushes A -> tag 3
    th.compare_exchange_strong(h, pack(1, tag(h) + 1));
    bool ok2 = cas_pop(seen);                           // thread 1's stale CAS
    std::printf("tagged:   thread 1 CAS %s (expected tag %u, head tag %u)", ok2 ? "succeeded" : "failed",
                tag(seen), tag(th.load()));
    seen = th.load(); bool ok3 = cas_pop(seen);         // retry with a fresh read
    std::printf("; retry %s, popped node %u, head is now node %u\n", ok3 ? "succeeded" : "failed",
                idx(seen), idx(th.load()));
    return !(ok && !ok2 && ok3 && idx(th.load()) == 3);
}
