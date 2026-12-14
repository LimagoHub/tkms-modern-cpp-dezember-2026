// demo: Ein Objekt, dessen Invariante von der Hardware abhaengt. Der
// Konstruktor kann ohne Exceptions nicht scheitern, also prueft eine
// Fabrikfunktion vorher und liefert "vielleicht ein Objekt".
// std::optional ist C++17.
#include "raii.hpp"
#include <optional>
#include <utility>

class SensorLink {
public:
    // Liefert kein Objekt, wenn das Geraet fehlt oder den Selbsttest nicht besteht.
    [[nodiscard]] static auto open(int addr) -> std::optional<SensorLink> {   // [[nodiscard]]: C++17
        Device dev{addr};
        if (!dev.valid()) return std::nullopt;
        PoolBuffer probe = take_buffer();
        if (!probe || hw::dev_read(dev.fd(), probe.get()) < 0) return std::nullopt;
        return SensorLink{std::move(dev)};
    }

    auto read_first_byte() const -> int {
        PoolBuffer b = take_buffer();
        if (!b || hw::dev_read(dev_.fd(), b.get()) < 0) return -1;
        return b->data[0];
    }

private:
    explicit SensorLink(Device dev) : dev_{std::move(dev)} {}   // Invariante: dev_ ist gueltig
    Device dev_;
};

auto main() -> int {
    const int addrs[] = {1, 3, 5};
    for (int addr : addrs) {
        if (auto link = SensorLink::open(addr)) {   // leer: false
            std::printf("Adresse %d: verbunden, erstes Byte %d\n", addr, link->read_first_byte());
        } else {
            std::printf("Adresse %d: kein Sensor\n", addr);
        }
    }
    // SensorLink::open(1);    // Warnung: Rueckgabewert verworfen
    hw::report();
}
