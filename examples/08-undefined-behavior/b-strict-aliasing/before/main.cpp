// before: Ein Sendepuffer wird ueber Zeiger verschiedener Typen beschrieben,
// wie es in Protokollcode ueblich ist: erst ein Kopfwort, dann ein Messwert
// an dieselbe Stelle. Strict aliasing: Ein Schreibzugriff ueber float* darf
// nach Standard kein uint32_t aendern. Der Compiler liest deshalb den alten Wert.
//
// Lokal:            Preset mingw-debug gegen mingw-release, Ausgaben vergleichen.
// Compiler Explorer: x86-64 gcc 13.1, -O0 gegen -O2, Funktion stamp.
#include <cstdio>
#include <stdint.h>

// Schreibt die Kennung, ueberschreibt sie mit dem Messwert (das Protokoll
// erlaubt das fuer Kurztelegramme) und liefert das Wort, das gesendet wird.
uint32_t stamp(uint32_t* word, float* value, float v) {
    *word = 0xA5A5A5A5u;
    *value = v;
    return *word;
}

int main() {
    uint32_t slot = 0;
    const uint32_t sent = stamp(&slot, reinterpret_cast<float*>(&slot), 1.0f);
    std::printf("gesendet: 0x%08X (erwartet 0x3F800000, die Bits von 1.0f)\n",
                static_cast<unsigned>(sent));
}
