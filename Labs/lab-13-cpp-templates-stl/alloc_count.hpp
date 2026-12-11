// Counting allocator for Lab 13: replaces the global operator new/delete so that EVERY container
// (small_vector, std::vector, std::deque, std::list) is counted the same way, with no allocator
// template parameter. Replacement functions must be defined exactly once per program, so include
// this header from exactly one .cpp file of each executable.
#pragma once

#include <cstddef>
#include <cstdlib>
#include <new>

inline std::size_t g_allocs = 0;    // calls to operator new since program start
inline std::size_t g_frees = 0;     // calls to operator delete with a non-null pointer
inline std::size_t g_bytes = 0;     // bytes requested from operator new

// GCC pairs operator new with operator delete and, once both are inlined, warns that free() gets a
// pointer "from operator new"; here both sides are malloc/free, so the warning is a false positive.
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wmismatched-new-delete"
#endif
void* operator new(std::size_t n) {
    ++g_allocs;
    g_bytes += n;
    if (void* p = std::malloc(n ? n : 1)) return p;
    throw std::bad_alloc{};
}
void operator delete(void* p) noexcept {
    if (p) ++g_frees;
    std::free(p);
}
void operator delete(void* p, std::size_t) noexcept { operator delete(p); }
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic pop
#endif

/// Snapshot of the counters; subtract two snapshots to get the cost of the code between them.
struct AllocStats {
    std::size_t allocs = g_allocs, frees = g_frees, bytes = g_bytes;
    AllocStats operator-(const AllocStats& o) const { return {allocs - o.allocs, frees - o.frees, bytes - o.bytes}; }
};
