// A9 before: Zustandsbehaftetes Funktionsobjekt mit std::for_each.
// Ziel: Summe und Anzahl der ADC-Messwerte eines Blocks.
// Der Fehler: Das Ergebnis wird aus dem falschen Objekt gelesen.
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <vector>

struct SampleSum {
    std::int32_t sum = 0;   // Akkumulator breiter als die Messwerte
    unsigned count = 0;

    void operator()(std::int16_t sample) {
        sum += sample;
        ++count;
    }
};

int main() {
    const std::vector<std::int16_t> block{812, 815, 809, 30000, 811, 30000};

    SampleSum stats;
    std::for_each(block.begin(), block.end(), stats);   // stats wird KOPIERT

    // for_each hat auf einer Kopie gezaehlt. stats ist unveraendert.
    std::printf("Summe: %ld, Anzahl: %u\n", static_cast<long>(stats.sum), stats.count);
    return 0;
}
