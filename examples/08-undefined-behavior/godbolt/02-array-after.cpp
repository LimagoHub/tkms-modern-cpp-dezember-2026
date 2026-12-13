// Compiler Explorer: x86-64 gcc 13.1, -O2. Daneben 02-array-before.cpp.
#include <array>
#include <cstdint>
#include <numeric>

template <std::size_t N>
std::int32_t sum(const std::array<std::int16_t, N>& s) {
    return std::accumulate(s.begin(), s.end(), std::int32_t{0});
}

std::int32_t sum_block() {
    std::array<std::int16_t, 16> block{};
    std::iota(block.begin(), block.end(), std::int16_t{0});
    return sum(block);
}
