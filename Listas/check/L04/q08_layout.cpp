// L04 Q8 (original): class layout and the hidden 'this' parameter.
// g++ -std=c++20 -O2 -S -mabi=sysv q08_layout.cpp  -> System V: this in %rdi
// g++ -std=c++20 -O2 -S          q08_layout.cpp  -> Windows x64: this in %rcx
#include <cstddef>
#include <cstdio>

struct Point {
    int x, y;
    int sum() const;
    void scale(int k);
};
int Point::sum() const { return x + y; }
void Point::scale(int k) { x *= k; y *= k; }

struct VPoint {
    int x, y;
    virtual int sum() const;
    virtual ~VPoint() = default;
};
int VPoint::sum() const { return x + y; }

int point_sum(const Point* p) { return p->x + p->y; }   // the C equivalent of Point::sum

int main() {
    std::printf("sizeof(Point)=%zu offsetof x=%zu y=%zu\n", sizeof(Point), offsetof(Point, x), offsetof(Point, y));
    std::printf("sizeof(VPoint)=%zu alignof=%zu\n", sizeof(VPoint), alignof(VPoint));
    Point p{3, 4};
    p.scale(2);
    std::printf("p.sum()=%d point_sum(&p)=%d\n", p.sum(), point_sum(&p));
}
