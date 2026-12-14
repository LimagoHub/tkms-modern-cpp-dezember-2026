// after (C++17): Derselbe Treiber mit den kleinen Sprachmitteln aus C++17.
// Keins davon aendert, was das Programm tut. Jedes nimmt dem Leser oder dem
// Compiler eine Stelle ab, die vorher Konvention war.
#include <array>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <mutex>
#include <utility>

namespace drv::uart {                                     // verschachtelter Namespace

// inline-Variable: eine Definition fuer das ganze Programm, auch im Header.
inline constexpr std::uint32_t default_baud{115200};

enum class Parity { none, even, odd };

class Port {
public:
    [[nodiscard]] auto configure(std::uint32_t baud, Parity parity) -> bool {
        std::lock_guard lock{m_};                         // CTAD: <std::mutex> ergibt sich
        if (baud == 0) return false;
        baud_ = baud;
        frame_bits_ = 9;
        switch (parity) {
        case Parity::even:
        case Parity::odd:
            ++frame_bits_;
            [[fallthrough]];                              // Absicht, keine Warnung
        case Parity::none:
            ++frame_bits_;
            break;
        }
        return true;
    }
    auto settings() const -> std::pair<std::uint32_t, int> {
        std::lock_guard lock{m_};
        return {baud_, frame_bits_};
    }
private:
    mutable std::mutex m_;
    std::uint32_t baud_{default_baud};
    int frame_bits_{10};
};

}  // namespace drv::uart

auto main() -> int {
    drv::uart::Port port;
    // port.configure(0, drv::uart::Parity::none);        // Warnung: Rueckgabewert ignoriert
    if (!port.configure(0, drv::uart::Parity::none))
        std::printf("Baud 0 abgelehnt\n");
    [[maybe_unused]] const bool ok = port.configure(9600, drv::uart::Parity::even);
    assert(ok);

    const auto [baud, bits] = port.settings();
    std::printf("Baud %u, %d Bit pro Zeichen\n", static_cast<unsigned>(baud), bits);

    // CTAD bei std::array: Der Elementtyp kommt aus den Initialisierern.
    // std::array frame{0x02, 0x41, 0x03} waere std::array<int, 3>.
    const std::array<std::uint8_t, 3> frame{0x02, 0x41, 0x03};
    std::printf("Rahmen: %u Bytes\n", static_cast<unsigned>(frame.size()));
}
