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
    BusLock& operator=(const BusLock&) = delete;
};

class Device {
public:
    explicit Device(int addr) : fd_{hw::dev_open(addr)} {}
    ~Device() { if (fd_ >= 0) hw::dev_close(fd_); }
    Device(Device&& o) noexcept : fd_{std::exchange(o.fd_, -1)} {}
    Device& operator=(Device&&) = delete;     // hier nicht gebraucht
    bool valid() const { return fd_ >= 0; }
    int fd() const { return fd_; }
private:
    int fd_;
};

struct BufGive { void operator()(hw::Buffer* b) const { hw::buf_give(b); } };
using PoolBuffer = std::unique_ptr<hw::Buffer, BufGive>;
inline PoolBuffer take_buffer() { return PoolBuffer{hw::buf_take()}; }
