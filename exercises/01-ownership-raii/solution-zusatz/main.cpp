// Uebung 01, Zusatz: Geraet ueber int-Deskriptor, eigene RAII-Klasse.
#include <cstdio>

static int g_open_devices = 0;
int  dev_open_fd(const char* /*port*/, bool ok) { if (!ok) return -1; ++g_open_devices; return 3; }
void dev_close_fd(int /*fd*/) { --g_open_devices; }

class DeviceHandle {
public:
    explicit DeviceHandle(int fd) noexcept : fd_{fd} {}
    ~DeviceHandle() { if (fd_ >= 0) dev_close_fd(fd_); }
    DeviceHandle(const DeviceHandle&) = delete;
    DeviceHandle& operator=(const DeviceHandle&) = delete;
    int  get() const noexcept { return fd_; }
    explicit operator bool() const noexcept { return fd_ >= 0; }
private:
    int fd_;
};

DeviceHandle open_device(const char* port, bool ok) {
    return DeviceHandle{dev_open_fd(port, ok)};   // ab C++17: garantierte copy elision
}

int use(bool ok) {
    DeviceHandle dev = open_device("COM3", ok);
    if (!dev) return -1;
    return 0;
}

int main() {
    std::printf("%d %d\n", use(true), use(false));
    std::printf("offen: %d Geraete\n", g_open_devices);
}
