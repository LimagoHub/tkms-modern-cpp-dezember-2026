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
    BusLock& operator=(const BusLock&) = delete;
};

class Device {
public:
    explicit Device(int addr) : fd_{hw::dev_open(addr)} {
        if (fd_ < 0) throw std::runtime_error("Geraet antwortet nicht");
    }
    ~Device() { hw::dev_close(fd_); }       // fd_ ist immer gueltig
    Device(const Device&) = delete;
    Device& operator=(const Device&) = delete;

    void read(hw::Buffer& b) const {
        if (hw::dev_read(fd_, &b) < 0) throw std::runtime_error("Lesefehler");
    }

private:
    int fd_;
};

struct BufGive { void operator()(hw::Buffer* b) const { hw::buf_give(b); } };
using PoolBuffer = std::unique_ptr<hw::Buffer, BufGive>;

inline PoolBuffer take_buffer() {
    PoolBuffer b{hw::buf_take()};
    if (!b) throw std::runtime_error("kein Puffer frei");
    return b;
}
