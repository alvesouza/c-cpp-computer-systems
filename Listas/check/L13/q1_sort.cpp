// L13 Q1 (TC++PL 3e 13.9[5]): a sort() whose comparison criterion is a template argument.
#include <concepts>
#include <cstdio>
#include <functional>
#include <iterator>
#include <vector>

// Shell sort (TC++PL 13.5.2 shape). Cmp is a template argument: the call cmp(a,b) is
// resolved at compile time and inlined, unlike qsort's function pointer.
template <std::random_access_iterator It, class Cmp = std::less<>>
    requires std::indirect_strict_weak_order<Cmp, It>
void shell_sort(It first, It last, Cmp cmp = {}) {
    const auto n = last - first;
    for (auto gap = n / 2; gap > 0; gap /= 2)
        for (auto i = gap; i < n; ++i)
            for (auto j = i - gap; j >= 0 && cmp(first[j + gap], first[j]); j -= gap)
                std::iter_swap(first + j, first + j + gap);
}

struct Record { int count; double price; };

// Comparison criteria as types (the TC++PL style) ...
struct By_count { bool operator()(const Record& a, const Record& b) const { return a.count < b.count; } };
struct By_price { bool operator()(const Record& a, const Record& b) const { return a.price < b.price; } };

static void print(const char* title, const std::vector<Record>& v) {
    std::printf("%s:", title);
    for (const auto& r : v) std::printf(" (%d, %.2f)", r.count, r.price);
    std::printf("\n");
}

int main() {
    std::vector<Record> v{{3, 9.50}, {1, 12.00}, {7, 0.99}, {2, 4.25}, {5, 7.10}};
    shell_sort(v.begin(), v.end(), By_count{});
    print("by count", v);
    shell_sort(v.begin(), v.end(), By_price{});
    print("by price", v);
    // ... or a lambda: its closure type is deduced as Cmp.
    shell_sort(v.begin(), v.end(), [](const Record& a, const Record& b) { return a.price > b.price; });
    print("by price, descending", v);
    std::vector<int> w{5, 2, 9, 1};
    shell_sort(w.begin(), w.end());              // default criterion std::less<>
    std::printf("ints: %d %d %d %d\n", w[0], w[1], w[2], w[3]);
}
