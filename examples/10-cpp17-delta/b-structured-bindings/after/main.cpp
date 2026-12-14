// after (C++17): Structured bindings geben den Teilen eines Paars, einer
// Struktur oder eines Arrays Namen. if mit Initialisierung beschraenkt eine
// Hilfsvariable auf das if, in dem sie gebraucht wird.
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <numeric>

struct Stats {
    std::int16_t min;
    std::int16_t max;
    std::int32_t sum;
};

auto block_stats(const std::array<std::int16_t, 8>& block) -> Stats {
    const auto [lo, hi] = std::minmax_element(block.begin(), block.end());
    return Stats{*lo, *hi, std::accumulate(block.begin(), block.end(), std::int32_t{0})};
}

struct Register {
    std::uint8_t address;
    const char* name;
};

constexpr std::array<Register, 4> registers{{
    {0x00, "CTRL"}, {0x01, "STATUS"}, {0x10, "DATA"}, {0x20, "IRQ"}}};

auto main() -> int {
    const std::array<std::int16_t, 8> block{{12, -40, 7, 300, 0, -5, 18, 2}};

    const auto [min, max, sum] = block_stats(block);       // Namen statt s.min
    std::printf("min %d, max %d, Summe %d\n", min, max, static_cast<int>(sum));

    const auto [lo, hi] = std::minmax_element(block.begin(), block.end());
    std::printf("min an Index %d, max an Index %d\n",
                static_cast<int>(lo - block.begin()), static_cast<int>(hi - block.begin()));

    if (const auto it = std::find_if(registers.begin(), registers.end(),
                                     [](const Register& r) { return r.address == 0x10; });
        it != registers.end())
        std::printf("0x10 ist %s\n", it->name);
    // it gibt es hier nicht mehr.

    for (const auto& [address, name] : registers)
        std::printf("  0x%02X %s\n", address, name);
}
