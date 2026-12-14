// after: Dieselbe Auswertung mit Algorithmen (C++11) und Lambdas (C++11).
// Jede Zeile sagt, was sie tut. Keine Allokation, alles auf dem std::array.
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>

constexpr std::int16_t dropout = -32768;   // Sensor hat keinen Wert geliefert
constexpr std::int16_t saturated = 4095;   // ADC am Anschlag

auto main() -> int {
    std::array<std::int16_t, 10> samples = {120, dropout, dropout, 340, 4095,
                                            200, dropout, 3900, 4095, 90};

    // remove_if schiebt die gueltigen Werte nach vorn, in ihrer Reihenfolge,
    // und liefert das neue Ende. Dahinter steht Unbestimmtes, nicht mehr lesen.
    const auto first = samples.begin();
    const auto last = std::remove_if(first, samples.end(),
                                     [](std::int16_t v) { return v == dropout; });

    const std::int16_t limit = 3000;
    const auto above = std::count_if(first, last,
                                     [limit](std::int16_t v) { return v > limit; });
    const auto lowest = std::min_element(first, last);   // last, falls leer
    const auto sat = std::find(first, last, saturated);  // last, falls keiner

    std::printf("gueltige Werte:   %d (erwartet 7)\n", static_cast<int>(last - first));
    std::printf("ueber 3000:       %d (erwartet 3)\n", static_cast<int>(above));
    if (lowest != last)
        std::printf("Minimum:          %d (erwartet 90)\n", *lowest);
    if (sat != last)
        std::printf("erste Saettigung: Index %d (erwartet 2)\n", static_cast<int>(sat - first));
}
