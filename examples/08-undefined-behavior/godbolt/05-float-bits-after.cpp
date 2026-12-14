// Compiler Explorer: x86-64 gcc 13.1, -O2. Daneben 05-float-bits-before.cpp.
#include <cstdint>
#include <cstring>

auto float_bits(float v) -> std::uint32_t {
    std::uint32_t w;
    std::memcpy(&w, &v, sizeof w);
    return w;
}
