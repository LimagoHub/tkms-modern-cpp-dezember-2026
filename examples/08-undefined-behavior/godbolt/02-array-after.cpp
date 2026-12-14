// Compiler Explorer: x86-64 gcc 13.1, -O2. Daneben 02-array-before.cpp.
#include <array>
#include <cstdint>
#include <numeric>

template <std::size_t N>
auto sum(const std::array<std::int16_t, N>& s) -> std::int32_t {
    return std::accumulate(s.begin(), s.end(), std::int32_t{0});
}

auto sum_block() -> std::int32_t {
    std::array<std::int16_t, 16> block{};
    std::iota(block.begin(), block.end(), std::int16_t{0});
    return sum(block);
}
