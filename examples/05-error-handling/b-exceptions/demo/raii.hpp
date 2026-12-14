// RAII-Huellen um die C-Schicht, Fassung mit Exceptions: Jede Huelle prueft
// das Ergebnis der C-Funktion selbst und wirft. Wer sie benutzt, muss
// nichts mehr pruefen.
#pragma once
#include "hw.hpp"
#include <memory>
#include <stdexcept>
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
    explicit Device(int addr) : fd_{hw::dev_open(addr)} {
        if (fd_ < 0) throw std::runtime_error("Geraet antwortet nicht");
    }
    ~Device() { hw::dev_close(fd_); }       // fd_ ist immer gueltig
    Device(const Device&) = delete;
    auto operator=(const Device&) -> Device& = delete;

    auto read(hw::Buffer& b) const -> void {
        if (hw::dev_read(fd_, &b) < 0) throw std::runtime_error("Lesefehler");
    }

private:
    int fd_;
};

struct BufGive { auto operator()(hw::Buffer* b) const -> void { hw::buf_give(b); } };
using PoolBuffer = std::unique_ptr<hw::Buffer, BufGive>;

inline auto take_buffer() -> PoolBuffer {
    PoolBuffer b{hw::buf_take()};
    if (!b) throw std::runtime_error("kein Puffer frei");
    return b;
}
