// after: auto behaelt den Typ des Ausdrucks, Initialisierung mit {} (C++11)
// verbietet verlustbehaftete Umwandlungen, und wo umgewandelt werden muss,
// steht es da.
#include <cmath>
#include <cstdint>
#include <cstdio>

auto main() -> int {
    // 1. auto nimmt den Typ der Summe (int), nichts wird abgeschnitten.
    const std::uint8_t header_len = 8;
    const std::uint16_t payload_len = 65530;
    const auto total = header_len + payload_len;
    // std::uint16_t field{header_len + payload_len};   // Fehler: Verengung
    std::printf("Gesamtlaenge: %d (erwartet 65538)\n", total);

    // 2. Zaehler und Abstaende als vorzeichenbehaftete Typen.
    const int count = 3;
    const int offset = -1;
    std::printf("offset < count: %s (erwartet ja)\n", offset < count ? "ja" : "nein");

    // 3. Runden ist eine Entscheidung und steht im Code.
    const double ratio = 0.29;
    // int percent{ratio * 100};                        // Verengung: GCC warnt, MSVC Fehler
    const int percent = static_cast<int>(std::lround(ratio * 100));
    std::printf("Tastgrad: %d %% (erwartet 29)\n", percent);
}
