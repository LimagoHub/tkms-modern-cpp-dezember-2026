// after-swap: Die Regel haengt vom Ergebnis ab (Summe aller Verstaerkungen
// hoechstens 40). Pruefen kann man sie erst, wenn alle Aenderungen angewandt
// sind. Deshalb: an einer Kopie arbeiten, pruefen, dann tauschen.
#include <array>
#include <cstddef>
#include <cstdio>
#include <numeric>
#include <utility>

struct Update { int channel; int gain; };

struct GainTable {
    std::array<int, 4> gain;   // C++11
};

constexpr int max_total_gain = 40;   // Verstaerker-Netzteil

auto apply(GainTable& t, const Update* u, int n) -> bool {
    GainTable next = t;                                       // Kopie
    for (int i = 0; i < n; ++i) {
        if (u[i].channel < 0 || u[i].channel > 3) return false;
        if (u[i].gain < 1 || u[i].gain > 16) return false;
        next.gain[static_cast<std::size_t>(u[i].channel)] = u[i].gain;
    }
    if (std::accumulate(next.gain.begin(), next.gain.end(), 0) > max_total_gain)
        return false;                                         // erst am Ergebnis pruefbar
    std::swap(t, next);                                       // Festschreiben: noexcept
    return true;
}

auto print(const GainTable& t) -> void {
    std::printf("  Verstaerkungen: %d %d %d %d\n", t.gain[0], t.gain[1], t.gain[2], t.gain[3]);
}

auto main() -> int {
    GainTable table = {{1, 1, 1, 1}};
    const Update ok_batch[] = {{0, 4}, {1, 8}, {2, 16}, {3, 2}};    // Summe 30
    const Update hot_batch[] = {{2, 1}, {0, 16}, {3, 16}};          // jeder gueltig, Summe 41

    std::printf("apply 1: %s\n", apply(table, ok_batch, 4) ? "ok" : "abgelehnt");
    print(table);
    std::printf("apply 2: %s\n", apply(table, hot_batch, 3) ? "ok" : "abgelehnt");
    print(table);
}
