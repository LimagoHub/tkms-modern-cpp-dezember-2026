// Uebung 01, Zusatz: Geraet ueber int-Deskriptor, eigene RAII-Klasse.
#include <cstdio>

static int g_open_devices = 0;
auto dev_open_fd(const char* /*port*/, bool ok) -> int { if (!ok) return -1; ++g_open_devices; return 3; }
auto dev_close_fd(int /*fd*/) -> void { --g_open_devices; }

class DeviceHandle {
public:
    explicit DeviceHandle(int fd) noexcept : fd_{fd} {}
    ~DeviceHandle() { if (fd_ >= 0) dev_close_fd(fd_); }
    DeviceHandle(const DeviceHandle&) = delete;
    auto operator=(const DeviceHandle&) -> DeviceHandle& = delete;
    auto get() const noexcept -> int { return fd_; }
    explicit operator bool() const noexcept { return fd_ >= 0; }
private:
    int fd_;
};

auto open_device(const char* port, bool ok) -> DeviceHandle {
    return DeviceHandle{dev_open_fd(port, ok)};   // ab C++17: garantierte copy elision
}

auto use(bool ok) -> int {
    DeviceHandle dev = open_device("COM3", ok);
    if (!dev) return -1;
    return 0;
}

auto main() -> int {
    std::printf("%d %d\n", use(true), use(false));
    std::printf("offen: %d Geraete\n", g_open_devices);
}
