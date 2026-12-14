// Compiler Explorer: x86-64 gcc 13.1, -O2. Daneben 03-count-if-before.cpp.
#include <algorithm>
#include <cstdint>

auto count_above(const std::int16_t* s, int n, std::int16_t limit) -> long {
    return std::count_if(s, s + n, [limit](std::int16_t v) { return v > limit; });
}
