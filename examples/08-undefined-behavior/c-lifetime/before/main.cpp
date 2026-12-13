// before: Eine Referenz auf ein Member eines temporaeren Objekts. Das Objekt
// stirbt am Ende der Zeile, die Referenz lebt weiter. Im Debug-Build steht
// der alte Wert noch im Speicher, im Release-Build nicht.
//
// Lokal:            Preset mingw-debug gegen mingw-release, Ausgaben vergleichen.
// Compiler Explorer: x86-64 gcc 13.1, -O0 gegen -O2, Funktion main.
#include <cstdio>

struct Limits {
    int lo;
    int hi;
};

Limits read_limits() {   // z. B. aus dem EEPROM
    Limits l = {10, 20};
    return l;
}

// Liefert eine Referenz, damit nichts kopiert wird.
const int& upper(const Limits& l) { return l.hi; }

int main() {
    const int& hi = upper(read_limits());   // Limits stirbt hier
    int scratch[8];                         // anderer Code benutzt den Stack
    for (int i = 0; i < 8; ++i) scratch[i] = -i;
    std::printf("Obergrenze: %d (erwartet 20), scratch[7] = %d\n", hi, scratch[7]);
}
