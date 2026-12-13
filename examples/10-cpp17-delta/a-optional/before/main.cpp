// before (C++14): "Vielleicht ein Wert" als bool mit Ausgabeparameter oder
// als Sonderwert. Ob es einen Wert gibt, steht im Kommentar; der Typ sagt
// es nicht.
#include <array>
#include <cstddef>
#include <cstdio>

struct Calibration {
    int offset;
    int gain;
};

// Simuliertes EEPROM: Kanal 1 hat keine gueltige Kalibrierung.
const std::array<bool, 4> eeprom_valid{{true, false, true, true}};

// true, wenn out gueltig ist. Sonst bleibt out unveraendert.
bool read_calibration(int channel, Calibration& out) {
    if (channel < 0 || channel >= 4) return false;
    if (!eeprom_valid[static_cast<std::size_t>(channel)]) return false;
    out.offset = 10 * channel;
    out.gain = 100 + channel;
    return true;
}

// Index des ersten freien Puffers, -1 wenn keiner frei ist.
int find_free_buffer(const std::array<bool, 8>& in_use) {
    for (std::size_t i = 0; i < in_use.size(); ++i)
        if (!in_use[i]) return static_cast<int>(i);
    return -1;
}

int main() {
    for (int ch = 0; ch < 3; ++ch) {
        Calibration cal;                         // uninitialisiert bis zum Aufruf
        if (read_calibration(ch, cal))
            std::printf("Kanal %d: offset %d, gain %d\n", ch, cal.offset, cal.gain);
        else
            std::printf("Kanal %d: keine Kalibrierung\n", ch);
    }

    std::array<bool, 8> in_use{{true, true, true, false, true, true, true, true}};
    const int buf = find_free_buffer(in_use);
    if (buf >= 0) std::printf("freier Puffer: %d\n", buf);
    in_use[3] = true;
    const int none = find_free_buffer(in_use);
    std::printf("freier Puffer: %s\n", none >= 0 ? "ja" : "keiner");
}
