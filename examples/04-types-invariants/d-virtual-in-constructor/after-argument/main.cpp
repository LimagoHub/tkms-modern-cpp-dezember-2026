// after-argument: Die Basis fragt nicht nach unten, die abgeleitete Klasse
// reicht nach oben. Was frueher virtuell abgefragt wurde (das Registerfenster),
// berechnet Uart und gibt es dem Konstruktor von Device als Argument. Device
// braucht dafuer keine virtuelle Funktion mehr.
// Was nur Uart tun kann, steht im Konstruktor von Uart. Der laeuft, wenn
// Device fertig ist, also ist dort alles erlaubt.
// Voraussetzung: Nichts davon kann scheitern. Sonst siehe after-factory.
#include <cstdint>
#include <cstdio>

struct RegisterWindow {
    std::uint32_t base;
    std::uint32_t size;
};

class Device {
public:
    auto write(const char* msg) const -> void {
        std::printf("  [0x%08X] '%s' gesendet\n", window_.base, msg);
    }

protected:
    // Invariante hier vollstaendig: Ein Device hat immer ein Fenster.
    explicit Device(RegisterWindow window) : window_{window} {
        std::printf("  Device: Fenster 0x%08X, %u Bytes\n", window_.base, window_.size);
    }
    ~Device() = default;            // nur als Basis gedacht, nicht ueber Device* loeschen

    auto reg(std::uint32_t offset) const -> std::uint32_t { return window_.base + offset; }

private:
    RegisterWindow window_;
};

enum class UartPort { usart1, usart2 };   // enum class: C++11

class Uart final : public Device {
public:
    Uart(UartPort port, std::uint32_t baud) : Device{window_for(port)}, baud_{baud} {
        // Device ist fertig, baud_ ist gesetzt: geraetespezifische Einrichtung.
        std::printf("  Uart: Register 0x%08X <- %u Baud\n", reg(0x08), baud_);
    }

private:
    // static, weil sie vor dem Konstruktor von Device laeuft. Sie darf kein
    // Member von Uart anfassen, die gibt es zu diesem Zeitpunkt noch nicht.
    static constexpr auto window_for(UartPort port) -> RegisterWindow {   // constexpr: C++11
        return port == UartPort::usart1 ? RegisterWindow{0x40011000u, 0x400u}
                                        : RegisterWindow{0x40004400u, 0x400u};
    }

    std::uint32_t baud_;
};

auto main() -> int {
    const Uart debug{UartPort::usart1, 115200u};
    debug.write("start");

    const Uart modem{UartPort::usart2, 9600u};
    modem.write("AT");

    // Uart sensor;                         // Fehler: kein Standardkonstruktor
    // Device raw{RegisterWindow{0, 0}};    // Fehler: Konstruktor ist protected
}
