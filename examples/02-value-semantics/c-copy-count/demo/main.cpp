// demo: Wie oft wird wirklich kopiert? Probe zaehlt jede Kopie.
// Zum Vergleich mit -fno-elide-constructors bauen (nur GCC).
#include <array>
#include <cstdint>
#include <cstdio>

struct Probe {
    std::array<std::uint8_t, 256> payload{};
    Probe() = default;
    Probe(const Probe& o) : payload(o.payload) { ++copies; }
    auto operator=(const Probe& o) -> Probe& { payload = o.payload; ++assigns; return *this; }
    static int copies;
    static int assigns;
};
int Probe::copies = 0;
int Probe::assigns = 0;

auto make_unnamed() -> Probe { return Probe{}; }                   // C++17: garantiert keine Kopie
auto make_named() -> Probe { Probe p; p.payload[0] = 1; return p; }  // NRVO: erlaubt, nicht garantiert
auto by_value(Probe p) -> void { std::printf("  by_value sieht %d\n", p.payload[0]); }
auto by_cref(const Probe& p) -> void { std::printf("  by_cref sieht %d\n", p.payload[0]); }

auto report(const char* what) -> void {
    std::printf("%-28s Kopien=%d Zuweisungen=%d\n", what, Probe::copies, Probe::assigns);
    Probe::copies = Probe::assigns = 0;
}

auto main() -> int {
    Probe a = make_unnamed();   report("Probe a = make_unnamed();");
    Probe b = make_named();     report("Probe b = make_named();");
    by_value(b);                report("by_value(b);");
    by_cref(b);                 report("by_cref(b);");
    a = make_named();           report("a = make_named();");
    (void)a;
}
