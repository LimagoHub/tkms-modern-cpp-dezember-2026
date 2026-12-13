// before (C++14): Ein kleiner UART-Treiber. Alles korrekt, aber an vielen
// Stellen steht etwas, das der Compiler selbst wissen koennte, oder etwas,
// das nur im Kommentar steht.
#include <array>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <mutex>
#include <utility>

namespace drv {
namespace uart {

// In einem Header: static gibt jeder Uebersetzungseinheit eine eigene Kopie.
// Die Alternative ist extern im Header und die Definition in einer .cpp.
static const std::uint32_t default_baud = 115200;

enum class Parity { none, even, odd };

class Port {
public:
    // Rueckgabewert pruefen! (steht nur hier)
    bool configure(std::uint32_t baud, Parity parity) {
        std::lock_guard<std::mutex> lock{m_};
        if (baud == 0) return false;
        baud_ = baud;
        frame_bits_ = 9;                      // Start + 8 Daten
        switch (parity) {
        case Parity::even:
        case Parity::odd:
            ++frame_bits_;                    // Paritaetsbit
            /* fallthrough */
        case Parity::none:
            ++frame_bits_;                    // Stoppbit
            break;
        }
        return true;
    }
    std::pair<std::uint32_t, int> settings() const {
        std::lock_guard<std::mutex> lock{m_};
        return std::make_pair(baud_, frame_bits_);
    }
private:
    mutable std::mutex m_;
    std::uint32_t baud_ = default_baud;
    int frame_bits_ = 10;
};

}  // namespace uart
}  // namespace drv

int main() {
    drv::uart::Port port;
    port.configure(0, drv::uart::Parity::none);          // Fehler bleibt unbemerkt
    const bool ok = port.configure(9600, drv::uart::Parity::even);
    assert(ok);
    (void)ok;                                             // sonst Warnung mit NDEBUG

    const std::pair<std::uint32_t, int> s = port.settings();
    std::printf("Baud %u, %d Bit pro Zeichen\n", static_cast<unsigned>(s.first), s.second);

    const std::array<std::uint8_t, 3> frame{{0x02, 0x41, 0x03}};
    std::printf("Rahmen: %u Bytes\n", static_cast<unsigned>(frame.size()));
}
