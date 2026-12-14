// A8 variadic templates, after: Fold Expressions (C++17) statt Rekursion,
// Rueckgabetyp per Ableitung (C++14) statt festgenagelt.
#include <cstdint>
#include <cstdio>
#include <iostream>
#include <type_traits>

template <typename... Ts>
auto log_fields(const Ts&... fields) -> void {
    const char* sep = "";
    ((std::cout << sep << fields, sep = ";"), ...);   // Komma-Fold: der Reihe nach
    std::cout << '\n';
}

template <typename... Ts>
auto sum(Ts... values) {
    static_assert((std::is_arithmetic_v<Ts> && ...), "nur Zahlen");
    return (values + ...);   // leeres Paket baut nicht; (0 + ... + values) wenn gewollt
}

auto main() -> int {
    log_fields("COM3", 115200, 'N', 8, 1.5);
    const std::uint64_t ticks = (std::uint64_t{1} << 53) + 1;
    const auto total = sum(ticks, std::uint64_t{0});   // std::uint64_t, exakt
    std::printf("sum(ticks, 0)  = %llu\n", static_cast<unsigned long long>(total));
    std::printf("sum(1, 2.5)    = %.1f\n", sum(1, 2.5));   // int + double -> double
}
