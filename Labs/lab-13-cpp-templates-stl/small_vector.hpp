// small_vector<T, N> -- Lab 13 STARTER (original lab; see README.md).
//
// What this starter gives you: a correct, heap-only growable array with the interface the tests and
// the benchmark use. It already has value semantics, move semantics, geometric growth, the strong
// exception guarantee on growth (std::move_if_noexcept) and safe self-aliasing push_back.
//
// What it does NOT do yet (your tasks, see README.md):
//   TODO(1) small-buffer optimisation: keep up to N elements inline, allocate only beyond N;
//   TODO(2) C++20 constraints: T must be destructible and move-constructible; copy operations only
//           when T is copy-constructible; N > 0;
//   TODO(3) keep the strong guarantee and aliasing safety once elements can live inline;
//   TODO(4) fill in the iterator-invalidation table below and make the tests prove it.
//
// Iterator / reference invalidation (fill in for YOUR implementation, contrast with std::vector):
//   push_back / emplace_back : ...
//   pop_back                 : ...
//   reserve                  : ...
//   move construction        : ...   (std::vector: iterators into the source stay valid; inline elements?)
//   swap                     : ...
#pragma once

#include <cstddef>
#include <memory>
#include <new>
#include <type_traits>
#include <utility>

template <class T, std::size_t N>
class small_vector {
public:
    using value_type = T;
    using size_type = std::size_t;
    using iterator = T*;
    using const_iterator = const T*;

    small_vector() noexcept = default;

    // Copy: if an element copy throws, the delegated-to constructor has finished, so ~small_vector
    // runs and frees the buffer; nothing leaks.
    small_vector(const small_vector& other) : small_vector() {
        reserve(other.size_);
        for (const T& x : other) push_back(x);
    }

    small_vector(small_vector&& other) noexcept
        : data_(std::exchange(other.data_, nullptr)),
          size_(std::exchange(other.size_, 0)),
          cap_(std::exchange(other.cap_, 0)) {}

    // Copy-and-swap: by-value parameter gives copy assignment the strong guarantee and serves moves.
    small_vector& operator=(small_vector other) noexcept {
        swap(other);
        return *this;
    }

    ~small_vector() {
        clear();
        release();
    }

    T& operator[](size_type i) noexcept { return data_[i]; }
    const T& operator[](size_type i) const noexcept { return data_[i]; }
    T* data() noexcept { return data_; }
    const T* data() const noexcept { return data_; }
    iterator begin() noexcept { return data_; }
    iterator end() noexcept { return data_ + size_; }
    const_iterator begin() const noexcept { return data_; }
    const_iterator end() const noexcept { return data_ + size_; }
    size_type size() const noexcept { return size_; }
    size_type capacity() const noexcept { return cap_; }
    bool empty() const noexcept { return size_ == 0; }

    /// Ensures capacity() >= n. Strong guarantee: on exception *this is unchanged.
    void reserve(size_type n) {
        if (n > cap_) reallocate(n, nullptr);
    }

    void push_back(const T& x) { emplace_back(x); }
    void push_back(T&& x) { emplace_back(std::move(x)); }

    /// Constructs an element at the end from args. Strong guarantee. args may refer to an element of
    /// *this: on growth the new element is built in the new buffer before the old ones are moved.
    template <class... Args>
    T& emplace_back(Args&&... args) {
        if (size_ == cap_) {
            reallocate(cap_ == 0 ? 1 : 2 * cap_, [&](T* slot) { std::construct_at(slot, std::forward<Args>(args)...); });
        } else {
            std::construct_at(data_ + size_, std::forward<Args>(args)...);
        }
        return data_[size_++];
    }

    /// Precondition: !empty().
    void pop_back() noexcept { std::destroy_at(data_ + --size_); }

    void clear() noexcept {
        std::destroy(begin(), end());
        size_ = 0;
    }

    void swap(small_vector& other) noexcept {
        std::swap(data_, other.data_);
        std::swap(size_, other.size_);
        std::swap(cap_, other.cap_);
    }

private:
    // Moves the elements into a new buffer of capacity new_cap. If make_new is given it first builds
    // the element at index size_ of the new buffer (emplace_back's growth path). On any exception the
    // new buffer is cleaned up and *this is untouched (strong guarantee, as long as T's move is
    // noexcept or T is copyable: std::move_if_noexcept then copies).
    template <class F = std::nullptr_t>
    void reallocate(size_type new_cap, F make_new) {
        std::allocator<T> alloc;
        T* nb = alloc.allocate(new_cap);
        size_type built = 0;
        bool new_built = false;
        try {
            if constexpr (!std::is_same_v<F, std::nullptr_t>) {
                make_new(nb + size_);
                new_built = true;
            }
            for (; built < size_; ++built) std::construct_at(nb + built, std::move_if_noexcept(data_[built]));
        } catch (...) {
            std::destroy(nb, nb + built);
            if (new_built) std::destroy_at(nb + size_);
            alloc.deallocate(nb, new_cap);
            throw;
        }
        clear_keep_size();
        release();
        data_ = nb;
        cap_ = new_cap;
    }

    void clear_keep_size() noexcept { std::destroy(begin(), end()); }

    void release() noexcept {
        if (data_) std::allocator<T>{}.deallocate(data_, cap_);
        data_ = nullptr;
    }

    T* data_ = nullptr;
    size_type size_ = 0;
    size_type cap_ = 0;
    // TODO(1): inline storage for N elements, e.g. alignas(T) std::byte buf_[N * sizeof(T)];
};
