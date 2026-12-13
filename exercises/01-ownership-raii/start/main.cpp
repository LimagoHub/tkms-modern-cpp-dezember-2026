// Uebung 01: Messdaten vom Geraet in eine Datei schreiben, klassischer Stil.
// Absichtlich fehlerhaft: Ein Fehlerausgang laesst etwas offen.
#include <cstddef>
#include <stdint.h>
#include <cstdio>

// --- Simulierte Geraete-API im C-Stil (nicht aendern) ---------------------
struct Device { int fail_at; int reads; };
static int g_open_devices = 0;
static int g_open_files = 0;

Device* dev_open(const char* /*port*/, int fail_at) {
    if (fail_at == 0) return 0;                       // Geraet nicht da
    ++g_open_devices;
    Device* d = new Device;
    d->fail_at = fail_at;
    d->reads = 0;
    return d;
}
void dev_close(Device* d) { --g_open_devices; delete d; }
int dev_read(Device* d, uint8_t* out, std::size_t n) {
    if (++d->reads == d->fail_at) return -1;          // Lesefehler
    for (std::size_t i = 0; i < n; ++i) out[i] = static_cast<uint8_t>(i);
    return static_cast<int>(n);
}
FILE* tracked_fopen(const char* p, const char* m) {
    FILE* f = std::fopen(p, m);
    if (f) ++g_open_files;
    return f;
}
void tracked_fclose(FILE* f) { --g_open_files; std::fclose(f); }
// ---------------------------------------------------------------------------

int capture(const char* port, const char* file, int fail_at) {
    Device* dev = dev_open(port, fail_at);
    if (!dev) return -1;
    FILE* out = tracked_fopen(file, "wb");
    if (!out) { dev_close(dev); return -2; }
    uint8_t block[64];
    for (int i = 0; i < 4; ++i) {
        int n = dev_read(dev, block, sizeof block);
        if (n < 0) { tracked_fclose(out); return -3; }
        std::fwrite(block, 1, static_cast<std::size_t>(n), out);
    }
    tracked_fclose(out);
    dev_close(dev);
    return 0;
}

int main() {
    std::printf("ok:          %d\n", capture("COM3", "capture.bin", 99));
    std::printf("kein Geraet: %d\n", capture("COM3", "capture.bin", 0));
    std::printf("Datei:       %d\n", capture("COM3", "gibt/es/nicht/x.bin", 99));
    std::printf("Lesefehler:  %d\n", capture("COM3", "capture.bin", 3));
    std::printf("offen: %d Geraete, %d Dateien\n", g_open_devices, g_open_files);
}
