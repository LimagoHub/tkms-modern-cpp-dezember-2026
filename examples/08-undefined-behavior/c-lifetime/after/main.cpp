// after: Kleine Werte werden per Wert zurueckgegeben, und wer eine Referenz
// braucht, haelt das Objekt selbst am Leben. GCC 13 warnt bei der before-
// Fassung mit -Wdangling-reference (in -Wall enthalten).
//
// Lokal:            Preset mingw-debug gegen mingw-release, Ausgaben gleich.
// Compiler Explorer: x86-64 gcc 13.1, -O2 -Wall, before und after.
#include <array>
#include <cstdio>

struct Limits {
    int lo;
    int hi;
};

auto read_limits() -> Limits { return Limits{10, 20}; }   // z. B. aus dem EEPROM

auto upper(const Limits& l) -> int { return l.hi; }       // ein int kostet nichts

auto main() -> int {
    // Variante 1: upper gibt den Wert zurueck, nicht eine Referenz.
    const int hi = upper(read_limits());

    // Variante 2: das Ergebnis in einer Variablen halten. Sie lebt bis zum
    // Ende des Blocks, eine Referenz in sie hinein ist deshalb sicher.
    const Limits limits = read_limits();
    const int& hi_ref = limits.hi;

    std::array<int, 8> scratch{};
    for (std::size_t i = 0; i < scratch.size(); ++i) scratch[i] = -static_cast<int>(i);
    std::printf("Obergrenze: %d (erwartet 20), ueber Referenz %d, scratch[7] = %d\n",
                hi, hi_ref, scratch[7]);
}
