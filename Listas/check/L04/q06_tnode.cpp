// L04 Q6 (TC++PL 3e, 10.6[8] on 7.10[7]): Tnode as a class with constructor and destructor,
// owning its word on the free store, and a tree of Tnodes as a class.
#include <cassert>
#include <cstring>
#include <iostream>
#include <memory>
#include <sstream>

class Tnode {
    char* word_;                               // owned: allocated with new[] in the constructor
    int count_ = 1;
    std::unique_ptr<Tnode> left_, right_;      // owned subtrees
    friend class Tree;
public:
    explicit Tnode(const char* w) : word_(new char[std::strlen(w) + 1]) { std::strcpy(word_, w); }
    ~Tnode() { delete[] word_; }               // children are released by unique_ptr
    Tnode(const Tnode&) = delete;              // a node is never copied or moved: the tree
    Tnode& operator=(const Tnode&) = delete;   // moves unique_ptrs to nodes instead
};

// Binary search tree of words with counts. Rule of zero: move-only through unique_ptr.
// ponytail: recursive insert/print/destroy, depth = tree height; use an explicit stack for huge sorted inputs.
class Tree {
    std::unique_ptr<Tnode> root_;
    static void add(std::unique_ptr<Tnode>& n, const char* w) {
        if (!n) { n = std::make_unique<Tnode>(w); return; }
        int c = std::strcmp(w, n->word_);
        if (c == 0) ++n->count_;
        else add(c < 0 ? n->left_ : n->right_, w);
    }
    static void inorder(const Tnode* n, std::ostream& os) {
        if (!n) return;
        inorder(n->left_.get(), os);
        os << n->word_ << ' ' << n->count_ << '\n';
        inorder(n->right_.get(), os);
    }
    static void shape(const Tnode* n, std::ostream& os, int depth) {
        if (!n) return;
        os << std::string(2 * depth, ' ') << n->word_ << '\n';
        shape(n->left_.get(), os, depth + 1);
        shape(n->right_.get(), os, depth + 1);
    }
public:
    void add(const char* w) { add(root_, w); }
    void print_tree(std::ostream& os) const { shape(root_.get(), os, 0); }      // structure, preorder
    void print_sorted(std::ostream& os) const { inorder(root_.get(), os); }     // alphabetical
};

int main() {
    Tree t;
    for (const char* w : {"the", "quick", "brown", "fox", "jumps", "over", "the", "lazy", "dog"}) t.add(w);
    t.print_tree(std::cout);
    std::ostringstream s;
    t.print_sorted(s);
    std::cout << "--\n" << s.str();
    assert(s.str() == "brown 1\ndog 1\nfox 1\njumps 1\nlazy 1\nover 1\nquick 1\nthe 2\n");
    Tree u = std::move(t);                     // the implicit move of Tree transfers the root
    static_assert(!std::is_copy_constructible_v<Tree>);
}
