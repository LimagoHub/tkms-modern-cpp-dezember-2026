// after-two-phase: Erst alles pruefen, dann alles uebernehmen. Die Pruefung
// aendert nichts, das Uebernehmen kann nicht scheitern: starke Garantie ohne
// Kopie.
// Geht, solange die Pruefung eines Eintrags nicht vom Zwischenstand abhaengt.
// Gilt fuer Fehlercodes und fuer Exceptions gleichermassen.
#include <array>
#include <cstddef>
#include <cstdio>

struct Update { int channel; int gain; };

struct GainTable {
    std::array<int, 4> gain;   // C++11
};

auto valid(const Update& u) -> bool {
    return u.channel >= 0 && u.channel <= 3 && u.gain >= 1 && u.gain <= 16;
}

auto apply(GainTable& t, const Update* u, int n) -> bool {
    for (int i = 0; i < n; ++i)                      // Phase 1: kann scheitern, aendert nichts
        if (!valid(u[i])) return false;
    for (int i = 0; i < n; ++i)                      // Phase 2: aendert, kann nicht scheitern
        t.gain[static_cast<std::size_t>(u[i].channel)] = u[i].gain;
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
