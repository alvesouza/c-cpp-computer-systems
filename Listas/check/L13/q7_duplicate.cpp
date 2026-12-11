// L13 Q7 (TC++PL 3e 16.5[15]): duplicate_elements() from 16.3.6 and a correct version.
// Build twice:  g++ -std=c++20 q7_duplicate.cpp                     -> correct version only
//               g++ -std=c++20 -D_GLIBCXX_DEBUG -DRUN_BAD q7_duplicate.cpp -> runs the book's loop
//               under libstdc++ debug mode, which aborts at the first use of an invalid iterator.
#include <cstdio>
#include <string>
#include <vector>

using std::string;
using std::vector;

#ifdef RUN_BAD
void duplicate_elements(vector<string>& f)      // the book's code, verbatim apart from std::
{
    for (vector<string>::iterator p = f.begin(); p != f.end(); ++p) f.insert(p, *p); // No!
}
#endif

void duplicate_elements_ok(vector<string>& f)
{
    for (auto p = f.begin(); p != f.end(); p += 2)
        p = f.insert(p, *p);                     // insert returns a valid iterator to the copy
}

int main() {
    vector<string> f{"don't", "do", "this"};
    std::printf("size=%zu capacity=%zu\n", f.size(), f.capacity());
#ifdef RUN_BAD
    duplicate_elements(f);
#else
    duplicate_elements_ok(f);
#endif
    for (const auto& s : f) std::printf("%s ", s.c_str());
    std::printf("\n");
}
