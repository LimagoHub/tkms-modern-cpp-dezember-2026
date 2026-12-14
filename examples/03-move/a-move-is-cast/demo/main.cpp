// demo: std::move bewegt nichts. Es ist ein Cast auf rvalue, und was dann
// passiert, entscheidet der Typ. Probe zaehlt Kopien und Moves.
#include <cstdio>
#include <utility>

struct Probe {
    int value = 0;
    Probe() = default;
    Probe(const Probe& o) : value{o.value} { ++copies; }
    Probe(Probe&& o) noexcept : value{o.value} { o.value = -1; ++moves; }
    static int copies;
    static int moves;
};
int Probe::copies = 0;
int Probe::moves = 0;

auto report(const char* what) -> void {
    std::printf("%-34s Kopien=%d Moves=%d\n", what, Probe::copies, Probe::moves);
    Probe::copies = Probe::moves = 0;
}

auto main() -> int {
    Probe a;
    a.value = 42;

    auto&& r = std::move(a);              report("auto&& r = std::move(a);");
    (void)r;                              // nur ein Cast: nichts passiert

    Probe b = std::move(a);               report("Probe b = std::move(a);");
    std::printf("  a.value nach dem Move: %d\n", a.value);

    const Probe c = b;                    report("const Probe c = b;");
    Probe d = std::move(c);               report("Probe d = std::move(c);  // const!");

    int n = 7;
    int m = std::move(n);                 // int hat keinen Move: Kopie
    std::printf("  int: n=%d m=%d\n", n, m);
    (void)d;
}
