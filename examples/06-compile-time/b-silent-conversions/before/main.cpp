// before: Drei stille Umwandlungen. Jede kompiliert, keine meldet etwas
// (ohne Warnstufe), und jede liefert ein falsches Ergebnis.
#include <stdint.h>
#include <cstdio>

int main() {
    // 1. Abschneiden: Die Summe passt nicht in 16 Bit.
    uint8_t header_len = 8;
    uint16_t payload_len = 65530;
    uint16_t total = header_len + payload_len;
    std::printf("Gesamtlaenge: %u (erwartet 65538)\n", static_cast<unsigned>(total));

    // 2. Vorzeichen: -1 wird mit einem unsigned verglichen.
    unsigned int count = 3;
    int offset = -1;
    std::printf("offset < count: %s (erwartet ja)\n", offset < count ? "ja" : "nein");

    // 3. Gleitkomma nach int: abgeschnitten, nicht gerundet.
    double ratio = 0.29;
    int percent = ratio * 100;
    std::printf("Tastgrad: %d %% (erwartet 29)\n", percent);
}
