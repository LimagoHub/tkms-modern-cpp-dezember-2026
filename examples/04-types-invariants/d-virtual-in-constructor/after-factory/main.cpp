// after-factory: Der Selbsttest ist geraetespezifisch (virtuell) und kann
// scheitern. Beides geht im Konstruktor nicht: Virtuell ist dort nicht
// polymorph, und ohne Exceptions kann er keinen Fehler melden.
// Also bleibt es bei zwei Phasen, aber versteckt: Nur Device::create erzeugt
// Objekte, ruft danach den gemeinsamen Ablauf start() auf und gibt nur
// gestartete Geraete heraus. Wer ein Uart hat, hat ein gestartetes.
// Kein Heap: Das Ergebnis ist ein std::optional<D> (C++17).
#include <cstdint>
#include <cstdio>
#include <optional>
#include <type_traits>
#include <utility>

struct RegisterWindow {
    std::uint32_t base;
    std::uint32_t size;
};

class Device {
public:
    // Einziger Weg zu einem D. Leer, wenn der Start scheitert.
    template <class D, class... Args>                       // variadisch: C++11
    [[nodiscard]] static auto create(Args&&... args) -> std::optional<D> {   // [[nodiscard]]: C++17
        static_assert(std::is_base_of_v<Device, D>, "D muss von Device abgeleitet sein");
        D dev(std::forward<Args>(args)...);                 // D hat Device als friend
        if (!dev.start()) return std::nullopt;              // dev ist fertig: probe() ist polymorph
        return std::optional<D>{std::move(dev)};
    }

    auto write(const char* msg) const -> void {
        std::printf("  [0x%08X] '%s' gesendet\n", window_.base, msg);
    }

protected:
    explicit Device(RegisterWindow window) : window_{window} {}   // wie after-argument
    ~Device() = default;                                    // nicht ueber Device* loeschen
    Device(Device&&) = default;                             // verschiebbar fuer optional, nicht kopierbar
    auto operator=(Device&&) -> Device& = default;

    auto base() const -> std::uint32_t { return window_.base; }

private:
    // Der gemeinsame Ablauf, frueher init(). Privat: Nur create ruft ihn auf.
    auto start() -> bool {
        std::printf("  Device: Takt fuer 0x%08X eingeschaltet\n", window_.base);
        return probe();
    }
    virtual auto probe() -> bool = 0;   // pure virtual: hier sicher, das Objekt ist fertig

    RegisterWindow window_;
};

enum class UartPort { usart1, usart2 };

class Uart final : public Device {
    friend class Device;                // nur Device::create darf konstruieren

    Uart(UartPort port, std::uint32_t baud) : Device{window_for(port)}, baud_{baud} {}

    static constexpr auto window_for(UartPort port) -> RegisterWindow {
        return port == UartPort::usart1 ? RegisterWindow{0x40011000u, 0x400u}
                                        : RegisterWindow{0x40004400u, 0x400u};
    }

    auto probe() -> bool override {     // Loopback-Test, simuliert: an usart2 antwortet nichts
        const bool ok = base() != 0x40004400u;
        std::printf("  Uart: Loopback bei %u Baud %s\n", baud_, ok ? "ok" : "ohne Antwort");
        return ok;
    }

    std::uint32_t baud_;
};

auto main() -> int {
    if (const auto debug = Device::create<Uart>(UartPort::usart1, 115200u)) {
        debug->write("start");
    }

    const auto modem = Device::create<Uart>(UartPort::usart2, 9600u);
    if (!modem) std::printf("  usart2: kein Geraet, nichts zu senden\n");

    // Uart sensor{UartPort::usart1, 9600u};               // Fehler: Konstruktor privat
    // Device::create<Uart>(UartPort::usart1, 9600u);      // Warnung: Ergebnis verworfen
}
