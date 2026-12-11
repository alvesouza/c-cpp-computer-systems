// L13 Q4 (Sutter, More Exceptional C++, Item 7): erase + reserve does not shrink; swap and
// shrink_to_fit do (shrink_to_fit is a non-binding request; libstdc++ honours it).
#include <cstdio>
#include <deque>
#include <vector>

struct C { int x = 0; };

int main() {
    std::vector<C> c(10000);
    std::printf("after vector<C> c(10000): size=%zu capacity=%zu\n", c.size(), c.capacity());
    c.erase(c.begin() + 10, c.end());
    std::printf("after erase(begin()+10, end()): size=%zu capacity=%zu\n", c.size(), c.capacity());
    c.reserve(10);
    std::printf("after reserve(10): size=%zu capacity=%zu\n", c.size(), c.capacity());
    std::vector<C>(c).swap(c);                       // C++98 shrink-to-fit idiom
    std::printf("after vector<C>(c).swap(c): size=%zu capacity=%zu\n", c.size(), c.capacity());
    std::vector<C>().swap(c);                         // clear and free everything
    std::printf("after vector<C>().swap(c): size=%zu capacity=%zu\n", c.size(), c.capacity());

    std::vector<C> d(10000);
    d.erase(d.begin() + 10, d.end());
    d.shrink_to_fit();                                // C++11
    std::printf("shrink_to_fit: size=%zu capacity=%zu\n", d.size(), d.capacity());
    d.clear();
    std::printf("clear: size=%zu capacity=%zu\n", d.size(), d.capacity());

    std::deque<C> q(10000);
    q.erase(q.begin() + 10, q.end());                 // deque frees unused blocks itself
    std::deque<C>(q).swap(q);
    std::printf("deque after swap: size=%zu\n", q.size());
}
