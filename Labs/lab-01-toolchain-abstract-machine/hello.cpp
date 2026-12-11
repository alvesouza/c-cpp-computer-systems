// Lab 01 smoke target: same report from C++20.
#include <climits>
#include <cstdio>

int main() {
    std::printf("hello, world (C++ %ld)\n", static_cast<long>(__cplusplus));
    std::printf("CHAR_BIT=%d sizeof(int)=%zu sizeof(long)=%zu sizeof(void*)=%zu\n",
                CHAR_BIT, sizeof(int), sizeof(long), sizeof(void*));
    return 0;
}
