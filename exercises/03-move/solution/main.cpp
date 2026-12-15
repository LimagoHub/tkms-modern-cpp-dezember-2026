// solution: Das Handle ist verschiebbar. Es wandert als Wert durchs
// Programm, der Besitz steht im Typ, und es gibt kein new und kein delete.
#include "device.hpp"
#include <type_traits>
#include <utility>
#include <vector>

class DeviceHandle {
public:
    explicit DeviceHandle(const char* name) : fd_{dev::open(name)} {}
    ~DeviceHandle() { reset(); }

    DeviceHandle(const DeviceHandle&) = delete;             // C++11
    auto operator=(const DeviceHandle&) -> DeviceHandle& = delete;

    DeviceHandle(DeviceHandle&& other) noexcept             // C++11
        : fd_{std::exchange(other.fd_, -1)} {}              // std::exchange: C++14

    auto operator=(DeviceHandle&& other) noexcept -> DeviceHandle& {
        if (this != &other) {
            reset();                                        // eigenen Deskriptor zuerst schliessen
            fd_ = std::exchange(other.fd_, -1);
        }
        return *this;
    }

    auto fd() const -> int { return fd_; }
    auto valid() const -> bool { return fd_ >= 0; }

    auto reset() -> void {
        if (fd_ >= 0) dev::close(std::exchange(fd_, -1));
    }

private:
    int fd_;
};

static_assert(!std::is_copy_constructible<DeviceHandle>::value, "Handle darf nicht kopierbar sein");
static_assert(std::is_nothrow_move_constructible<DeviceHandle>::value, "Move muss noexcept sein");
static_assert(std::is_nothrow_move_assignable<DeviceHandle>::value, "Move-Zuweisung muss noexcept sein");

// Liefert ein leeres Handle, wenn das Geraet nicht antwortet. Kein Leck:
// h schliesst seinen Deskriptor im Destruktor.
auto open_checked(const char* name) -> DeviceHandle {
    DeviceHandle h{name};
    if (!dev::ping(h.fd(), name)) {
        std::printf("  %s antwortet nicht\n", name);
        h.reset();
    }
    return h;   // benanntes Objekt: NRVO oder Move, nie Kopie
}

// Der Bus besitzt seine Geraete. Die Signatur sagt es: attach nimmt per Wert.
class Bus {
public:
    auto attach(DeviceHandle h) -> void { devices_.push_back(std::move(h)); }
    auto size() const -> std::size_t { return devices_.size(); }

private:
    std::vector<DeviceHandle> devices_;   // Rule of Zero: nichts selbst schreiben
};

auto main() -> int {
    {
        Bus bus;
        const char* names[] = {"adc0", "xdac0", "adc1"};
        for (const char* name : names) {
            DeviceHandle h = open_checked(name);
            if (h.valid()) bus.attach(std::move(h));
        }
        std::printf("am Bus: %zu Geraete\n", bus.size());

        DeviceHandle spare = open_checked("adc2");
        spare = open_checked("adc3");   // adc2 wird hier geschlossen
    }
    dev::report();
}
