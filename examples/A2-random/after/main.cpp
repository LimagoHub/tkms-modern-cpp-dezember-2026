// A2 random, after: Engine (Zustand), Verteilung (Form) und Seed sind getrennt.
// Der Zustand ist ein Objekt und gehoert dem, der ihn anlegt.
#include <cstdio>
#include <random>

auto main() -> int {
    std::random_device rd;   // Quelle fuer den Seed, nicht fuer die Werte
    std::mt19937 engine{rd()};
    std::uniform_int_distribution<int> jitter_us{0, 19999};   // geschlossenes Intervall

    int lower = 0, upper = 0;
    for (int i = 0; i < 1000000; ++i) {
        if (jitter_us(engine) < 10000) ++lower; else ++upper;
    }
    std::printf("untere Haelfte: %d  obere Haelfte: %d\n", lower, upper);

    // Reproduzierbar fuer Tests: fester Seed. Die Engine ist vom Standard
    // festgelegt, der 10000. Wert mit Default-Seed ist 4123659995.
    std::mt19937 fixed;
    fixed.discard(9999);
    std::printf("mt19937, 10000. Wert: %lu\n", static_cast<unsigned long>(fixed()));

    // Die Verteilung dagegen nicht: Gleicher Seed, andere Bibliothek, andere Zahl.
    std::mt19937 seeded{4711};
    std::normal_distribution<double> noise{0.0, 1.0};
    std::printf("noise(mt19937{4711}) = %.6f (MinGW und MSVC vergleichen)\n", noise(seeded));
}
