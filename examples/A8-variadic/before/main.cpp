// A8 variadic templates, before: C++11-Stand. Rekursion mit Abbruch-Ueberladung.
// Nicht falsch, aber umstaendlich, und der Rueckgabetyp von sum ist festgenagelt.
#include <cstdint>
#include <cstdio>
#include <iostream>
#include <type_traits>

void log_fields() { std::cout << '\n'; }

template <typename T, typename... Rest>
void log_fields(const T& head, const Rest&... rest) {
    std::cout << head << (sizeof...(rest) > 0 ? ";" : "");
    log_fields(rest...);
}

template <typename T>
double sum(T value) {
    static_assert(std::is_arithmetic<T>::value, "nur Zahlen");
    return value;
}

// decltype(head + sum(rest...)) geht nicht: Die eigene Ueberladung ist im
// Rueckgabetyp noch nicht sichtbar. Also double, fuer alle Typen.
template <typename T, typename... Rest>
double sum(T head, Rest... rest) {
    static_assert(std::is_arithmetic<T>::value, "nur Zahlen");
    return head + sum(rest...);
}

int main() {
    log_fields("COM3", 115200, 'N', 8, 1.5);
    const std::uint64_t ticks = (std::uint64_t{1} << 53) + 1;
    std::printf("sum(ticks, 0)  = %.0f (erwartet 9007199254740993)\n", sum(ticks, std::uint64_t{0}));
}
