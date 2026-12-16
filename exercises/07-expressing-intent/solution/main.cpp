// Uebung 07, Loesung: std::array (C++11), Span<T> fuer die gueltigen
// Eintraege, Algorithmen (C++11) mit Lambdas statt Indexschleifen.
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <iterator>
#include <numeric>
#include "span.hpp"

struct Event {
    std::uint32_t time_ms;
    std::uint16_t code;       // Bit 15 gesetzt: Fehler
    std::uint16_t duration;   // Ausfallzeit in ms, nur bei Fehlern
};

constexpr std::uint16_t error_bit = 0x8000;
using Log = Span<const Event>;

auto is_error(const Event& e) -> bool { return (e.code & error_bit) != 0; }

auto count_errors(Log log) -> int {
    return static_cast<int>(std::count_if(log.begin(), log.end(), is_error));
}

auto total_downtime(Log log) -> unsigned {
    return std::accumulate(log.begin(), log.end(), 0u,
        [](unsigned sum, const Event& e) { return is_error(e) ? sum + e.duration : sum; });
}

auto in_order(Log log) -> bool {
    return std::is_sorted(log.begin(), log.end(),
        [](const Event& a, const Event& b) { return a.time_ms < b.time_ms; });
}

// Index des letzten Fehlers, -1 wenn keiner. Rueckwaerts suchen heisst:
// vorwaerts ueber reverse_iterator (C++98) suchen.
auto last_error(Log log) -> int {
    const std::reverse_iterator<const Event*> rbegin{log.end()}, rend{log.begin()};
    const auto it = std::find_if(rbegin, rend, is_error);
    if (it == rend) return -1;
    return static_cast<int>(std::distance(log.begin(), it.base())) - 1;   // base() zeigt eins dahinter
}

auto main() -> int {
    // Ringspeicher des Geraets: 8 gueltige Eintraege, dahinter alte Reste.
    const std::array<Event, 10> storage = {{
        {100, 0x8001, 40}, {250, 0x0002, 0}, {300, 0x0003, 0}, {420, 0x8004, 15},
        {500, 0x0001, 0},  {610, 0x0002, 0}, {700, 0x0005, 0}, {820, 0x0003, 0},
        {90,  0x8009, 99}, {95,  0x0001, 0}}};
    const Log log = Log{storage}.first(8);   // nur die gueltigen

    std::printf("Fehler:        %d\n", count_errors(log));
    std::printf("Ausfallzeit:   %u ms\n", total_downtime(log));
    std::printf("zeitlich sortiert: %s\n", in_order(log) ? "ja" : "nein");
    std::printf("letzter Fehler: Index %d\n", last_error(log));
}
