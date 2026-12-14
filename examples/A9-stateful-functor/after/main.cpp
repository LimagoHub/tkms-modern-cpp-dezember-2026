// A9 after: Das Ergebnis eines zustandsbehafteten Funktionsobjekts einsammeln.
// std::for_each nimmt das Funktionsobjekt by value und gibt es am Ende
// zurueck (C++98: Kopie, seit C++11 per move). Drei Wege, an den Zustand
// zu kommen:
//   1. Rueckgabewert von for_each verwenden.
//   2. std::ref (C++11, <functional>): for_each arbeitet auf dem Original.
//   3. Lambda, das eine lokale Variable per Referenz captured (C++11).
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <vector>

struct SampleSum {
    std::int32_t sum = 0;   // Akkumulator breiter als die Messwerte
    unsigned count = 0;

    auto operator()(std::int16_t sample) -> void {
        sum += sample;
        ++count;
    }

    auto mean() const -> std::int32_t { return count == 0 ? 0 : sum / static_cast<std::int32_t>(count); }
};

static auto print(const char* how, const SampleSum& s) -> void {
    std::printf("%-12s Summe: %ld, Anzahl: %u, Mittel: %ld\n",
                how, static_cast<long>(s.sum), s.count, static_cast<long>(s.mean()));
}

auto main() -> int {
    const std::vector<std::int16_t> block{812, 815, 809, 30000, 811, 30000};

    // 1. Der Rueckgabewert ist das Objekt, das gezaehlt hat.
    const SampleSum stats = std::for_each(block.begin(), block.end(), SampleSum{});
    print("Rueckgabe:", stats);

    // 2. std::ref: for_each bekommt einen reference_wrapper; dessen
    //    operator() ruft das Original auf.
    SampleSum by_ref;
    std::for_each(block.begin(), block.end(), std::ref(by_ref));
    print("std::ref:", by_ref);

    // 3. Lambda: Der Zustand liegt sichtbar beim Aufrufer.
    std::int32_t sum = 0;
    unsigned count = 0;
    std::for_each(block.begin(), block.end(), [&sum, &count](std::int16_t sample) {
        sum += sample;
        ++count;
    });
    std::printf("%-12s Summe: %ld, Anzahl: %u\n", "Lambda:", static_cast<long>(sum), count);

    return 0;
}
