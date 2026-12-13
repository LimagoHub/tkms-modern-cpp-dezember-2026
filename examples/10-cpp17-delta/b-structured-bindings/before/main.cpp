// before (C++14): Mehrere Rueckgabewerte kommen als std::pair oder als
// Struktur zurueck und werden ueber .first, .second oder Member gelesen.
// Iteratoren fuer eine Suche leben bis zum Ende des Blocks.
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <utility>

struct Stats {
    std::int16_t min;
    std::int16_t max;
    std::int32_t sum;
};

Stats block_stats(const std::array<std::int16_t, 8>& block) {
    const auto mm = std::minmax_element(block.begin(), block.end());
    std::int32_t sum = 0;
    for (std::int16_t v : block) sum += v;
    return Stats{*mm.first, *mm.second, sum};
}

struct Register {
    std::uint8_t address;
    const char* name;
};

const std::array<Register, 4> registers{{
    {0x00, "CTRL"}, {0x01, "STATUS"}, {0x10, "DATA"}, {0x20, "IRQ"}}};

int main() {
    const std::array<std::int16_t, 8> block{{12, -40, 7, 300, 0, -5, 18, 2}};

    const Stats s = block_stats(block);
    std::printf("min %d, max %d, Summe %d\n", s.min, s.max, static_cast<int>(s.sum));

    const auto mm = std::minmax_element(block.begin(), block.end());
    std::printf("min an Index %d, max an Index %d\n",
                static_cast<int>(mm.first - block.begin()),
                static_cast<int>(mm.second - block.begin()));

    const auto it = std::find_if(registers.begin(), registers.end(),
                                 [](const Register& r) { return r.address == 0x10; });
    if (it != registers.end())
        std::printf("0x10 ist %s\n", it->name);
    // it ist hier noch gueltig und sichtbar, obwohl es nur fuer das if gebraucht wurde.

    for (const Register& r : registers)
        std::printf("  0x%02X %s\n", r.address, r.name);
}
