// Uebung 01, Loesung: Jede Ressource hat einen Besitzer-Typ.
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <memory>

// --- Simulierte Geraete-API im C-Stil (unveraendert) ----------------------
struct Device { int fail_at; int reads; };
static int g_open_devices = 0;
static int g_open_files = 0;

Device* dev_open(const char* /*port*/, int fail_at) {
    if (fail_at == 0) return nullptr;
    ++g_open_devices;
    return new Device{fail_at, 0};
}
void dev_close(Device* d) { --g_open_devices; delete d; }
int dev_read(Device* d, std::uint8_t* out, std::size_t n) {
    if (++d->reads == d->fail_at) return -1;
    for (std::size_t i = 0; i < n; ++i) out[i] = static_cast<std::uint8_t>(i);
    return static_cast<int>(n);
}
FILE* tracked_fopen(const char* p, const char* m) {
    FILE* f = std::fopen(p, m);
    if (f) ++g_open_files;
    return f;
}
void tracked_fclose(FILE* f) { --g_open_files; std::fclose(f); }
// ---------------------------------------------------------------------------

struct DeviceCloser {
    void operator()(Device* d) const { dev_close(d); }
};
using DevicePtr = std::unique_ptr<Device, DeviceCloser>;

struct FileCloser {
    void operator()(FILE* f) const { tracked_fclose(f); }
};
using FilePtr = std::unique_ptr<FILE, FileCloser>;

static_assert(sizeof(DevicePtr) == sizeof(Device*), "Deleter kostet nichts");

int capture(const char* port, const char* file, int fail_at) {
    DevicePtr dev{dev_open(port, fail_at)};
    if (!dev) return -1;
    FilePtr out{tracked_fopen(file, "wb")};   // nach dev: wird zuerst geschlossen
    if (!out) return -2;
    std::uint8_t block[64];
    for (int i = 0; i < 4; ++i) {
        int n = dev_read(dev.get(), block, sizeof block);
        if (n < 0) return -3;
        std::fwrite(block, 1, static_cast<std::size_t>(n), out.get());
    }
    return 0;
}

int main() {
    std::printf("ok:          %d\n", capture("COM3", "capture.bin", 99));
    std::printf("kein Geraet: %d\n", capture("COM3", "capture.bin", 0));
    std::printf("Datei:       %d\n", capture("COM3", "gibt/es/nicht/x.bin", 99));
    std::printf("Lesefehler:  %d\n", capture("COM3", "capture.bin", 3));
    std::printf("offen: %d Geraete, %d Dateien\n", g_open_devices, g_open_files);
}
