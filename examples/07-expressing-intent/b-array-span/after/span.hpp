// Span<T>: Zeiger und Laenge als ein Wert. Nicht besitzend, keine Allokation.
// Eine Teilmenge von std::span (erst C++20), geschrieben in C++11.
// Mit C++20: diese Datei loeschen, Span durch std::span ersetzen.
#pragma once
#include <array>
#include <cassert>
#include <cstddef>

template <typename T>
class Span {
public:
    constexpr Span(T* p, std::size_t n) : p_{p}, n_{n} {}
    template <typename U, std::size_t N>
    constexpr Span(std::array<U, N>& a) : p_{a.data()}, n_{N} {}
    template <typename U, std::size_t N>
    constexpr Span(const std::array<U, N>& a) : p_{a.data()}, n_{N} {}
    template <typename U>                       // Span<T> -> Span<const T>
    constexpr Span(Span<U> s) : p_{s.data()}, n_{s.size()} {}

    constexpr T* data() const { return p_; }
    constexpr std::size_t size() const { return n_; }
    constexpr bool empty() const { return n_ == 0; }
    constexpr T* begin() const { return p_; }
    constexpr T* end() const { return p_ + n_; }

    T& operator[](std::size_t i) const { assert(i < n_); return p_[i]; }
    Span first(std::size_t n) const { assert(n <= n_); return Span{p_, n}; }
    Span last(std::size_t n) const { assert(n <= n_); return Span{p_ + (n_ - n), n}; }
    Span subspan(std::size_t off) const { assert(off <= n_); return Span{p_ + off, n_ - off}; }

private:
    T* p_;
    std::size_t n_;
};
