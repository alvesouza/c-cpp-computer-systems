#include <cstdio>
int version_a();
int version_b();
int main() { std::printf("a=%d b=%d\n", version_a(), version_b()); }
