// before: C++98-Stil. Der Empfangspuffer gehoert einer Klasse, die Arbeit
// machen Hilfsfunktionen aus der gemeinsamen Bibliothek, mit Zeiger plus
// Laenge. Zweimal geht die Laenge unterwegs verloren, keiner der Fehler stuerzt ab.
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <stdint.h>

const std::size_t FRAME_MAX = 32;
const std::size_t HEADER = 4;   // Frame: 4 Byte Kopf, Nutzdaten, 1 Byte Pruefsumme

// --- buffer_util.h ---------------------------------------------------------
// Die 32 in der Klammer ist Dekoration: buf ist ein Zeiger.
inline void clear_buffer(uint8_t buf[FRAME_MAX]) { std::memset(buf, 0, sizeof(buf)); }

inline uint8_t sum8(const uint8_t* p, std::size_t n) {
    unsigned s = 0;
    for (std::size_t i = 0; i < n; ++i) s += p[i];
    return static_cast<uint8_t>(s);
}
// ---------------------------------------------------------------------------

class RxFrame {
public:
    RxFrame() : len_(0) { std::memset(buf_, 0x77, sizeof buf_); }  // Reste des vorigen Frames

    void clear() { clear_buffer(buf_); len_ = 0; }
    void receive() {
        const uint8_t wire[] = {0xA5, 0x01, 0x00, 0x04, 10, 20, 30, 40, 100};
        std::memcpy(buf_, wire, sizeof wire);
        len_ = sizeof wire;
    }
    bool checksum_ok() const {
        const uint8_t expected = buf_[len_ - 1];
        return sum8(buf_ + HEADER, len_ - 1) == expected;   // Kopf nicht abgezogen
    }
    uint8_t at(std::size_t i) const { return buf_[i]; }

private:
    uint8_t buf_[FRAME_MAX];
    std::size_t len_;
};

int main() {
    RxFrame frame;
    frame.clear();
    std::printf("nach clear: Byte 12 = 0x%02X (erwartet 0x00)\n", frame.at(12));

    frame.receive();
    std::printf("Pruefsumme: %s (erwartet gueltig)\n", frame.checksum_ok() ? "gueltig" : "falsch");
}
