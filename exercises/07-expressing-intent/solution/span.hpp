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

    constexpr auto data() const -> T* { return p_; }
    constexpr auto size() const -> std::size_t { return n_; }
    constexpr auto empty() const -> bool { return n_ == 0; }
    constexpr auto begin() const -> T* { return p_; }
    constexpr auto end() const -> T* { return p_ + n_; }

    auto operator[](std::size_t i) const -> T& { assert(i < n_); return p_[i]; }
    auto first(std::size_t n) const -> Span { assert(n <= n_); return Span{p_, n}; }
    auto last(std::size_t n) const -> Span { assert(n <= n_); return Span{p_ + (n_ - n), n}; }
    auto subspan(std::size_t off) const -> Span { assert(off <= n_); return Span{p_ + off, n_ - off}; }

private:
    T* p_;
    std::size_t n_;
};
