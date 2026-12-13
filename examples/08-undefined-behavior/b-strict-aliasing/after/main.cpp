// after: Die Bits eines float werden mit memcpy uebertragen, nicht ueber einen
// umgedeuteten Zeiger. memcpy ist fuer jeden Typ erlaubt, und der Compiler
// macht daraus bei -O2 einen einzigen Lade- oder Speicherbefehl.
// Ab C++20 gibt es dafuer std::bit_cast.
//
// Lokal:            Preset mingw-debug gegen mingw-release, Ausgaben gleich.
// Compiler Explorer: x86-64 gcc 13.1, -O2, Funktion float_bits: ein movd.
#include <cstdint>
#include <cstdio>
#include <cstring>

static_assert(sizeof(float) == sizeof(std::uint32_t), "float muss 32 Bit haben");

std::uint32_t float_bits(float v) {
    std::uint32_t w;
    std::memcpy(&w, &v, sizeof w);
    return w;
}

// Schreibt die Kennung, ueberschreibt sie mit dem Messwert und liefert das
// Wort, das gesendet wird. Es gibt nur noch einen Typ fuer den Slot.
std::uint32_t stamp(std::uint32_t& word, float v) {
    word = 0xA5A5A5A5u;
    word = float_bits(v);
    return word;
}

int main() {
    std::uint32_t slot = 0;
    const std::uint32_t sent = stamp(slot, 1.0f);
    std::printf("gesendet: 0x%08X (erwartet 0x3F800000, die Bits von 1.0f)\n",
                static_cast<unsigned>(sent));
}
