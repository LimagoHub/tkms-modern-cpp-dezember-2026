// RAII-Huellen um die C-Schicht, Fassung mit Exceptions: Jede Huelle prueft
// das Ergebnis der C-Funktion selbst und wirft eine fachliche Exception
// (errors.hpp). Wer sie benutzt, muss nichts mehr pruefen.
#pragma once
#include "errors.hpp"
#include "hw.hpp"
#include <memory>
#include <utility>

class BusLock {
public:
    BusLock() { hw::bus_lock(); }
    ~BusLock() { hw::bus_unlock(); }
    BusLock(const BusLock&) = delete;
    auto operator=(const BusLock&) -> BusLock& = delete;
};

class Device {
public:
    explicit Device(int addr) : addr_{addr}, fd_{hw::dev_open(addr)} {
        if (fd_ < 0) throw SensorError(addr_, "Geraet antwortet nicht");
    }
    ~Device() { hw::dev_close(fd_); }       // fd_ ist immer gueltig
    Device(const Device&) = delete;
    auto operator=(const Device&) -> Device& = delete;

    auto read(hw::Buffer& b) const -> void {
        if (hw::dev_read(fd_, &b) < 0) throw SensorError(addr_, "Lesefehler");
    }
    auto address() const noexcept -> int { return addr_; }

private:
    int addr_;
    int fd_;
};

struct BufGive { auto operator()(hw::Buffer* b) const -> void { hw::buf_give(b); } };
using PoolBuffer = std::unique_ptr<hw::Buffer, BufGive>;

inline auto take_buffer() -> PoolBuffer {
    PoolBuffer b{hw::buf_take()};
    if (!b) throw BufferExhausted("kein Puffer frei");
    return b;
}
