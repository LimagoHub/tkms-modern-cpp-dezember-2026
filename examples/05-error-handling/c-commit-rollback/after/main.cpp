// after: Erst an einer Kopie arbeiten, dann in einem Schritt uebernehmen.
// Scheitert etwas, bleibt das Original unveraendert (starke Garantie).
// Gilt fuer Fehlercodes und fuer Exceptions gleichermassen.
#include <array>
#include <cstdio>

struct Update { int channel; int gain; };

struct GainTable {
    std::array<int, 4> gain;   // C++11
};

auto apply(GainTable& t, const Update* u, int n) -> bool {
    GainTable next = t;                              // Kopie
    for (int i = 0; i < n; ++i) {
        if (u[i].channel < 0 || u[i].channel > 3) return false;
        if (u[i].gain < 1 || u[i].gain > 16) return false;
        next.gain[static_cast<std::size_t>(u[i].channel)] = u[i].gain;
    }
    t = next;                                        // Festschreiben: kann nicht scheitern
    return true;
}

auto print(const GainTable& t) -> void {
    std::printf("  Verstaerkungen: %d %d %d %d\n", t.gain[0], t.gain[1], t.gain[2], t.gain[3]);
}

auto main() -> int {
    GainTable table = {{1, 1, 1, 1}};
    const Update batch[] = {{0, 4}, {1, 8}, {2, 32}, {3, 2}};
    const bool ok = apply(table, batch, 4);
    std::printf("apply: %s\n", ok ? "ok" : "abgelehnt");
    print(table);
}
