// RAII-Huellen um die C-Schicht. Jede gibt genau eine Ressource frei.
#pragma once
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
    explicit Device(int addr) : fd_{hw::dev_open(addr)} {}
    ~Device() { if (fd_ >= 0) hw::dev_close(fd_); }
    Device(Device&& o) noexcept : fd_{std::exchange(o.fd_, -1)} {}
    auto operator=(Device&&) -> Device& = delete;     // hier nicht gebraucht
    auto valid() const -> bool { return fd_ >= 0; }
    auto fd() const -> int { return fd_; }
private:
    int fd_;
};

struct BufGive { auto operator()(hw::Buffer* b) const -> void { hw::buf_give(b); } };
using PoolBuffer = std::unique_ptr<hw::Buffer, BufGive>;
inline auto take_buffer() -> PoolBuffer { return PoolBuffer{hw::buf_take()}; }
