// before: Fehlerbehandlung mit goto, wie in Treibercode ueblich, in C wie in
// C++98. Jeder Fehlerpfad muss alles freigeben, was bis dahin belegt ist.
// Die Pruefsummen-Kontrolle kam spaeter dazu.
#include "hw.hpp"

// Liefert 0 bei Erfolg, sonst einen negativen Fehlercode.
int read_block(int addr, int* sum) {
    int rc = 0;
    hw::bus_lock();
    int fd = hw::dev_open(addr);
    if (fd < 0) { rc = -1; goto unlock; }

    {
        hw::Buffer* buf = hw::buf_take();
        if (!buf) { rc = -2; goto close; }

        if (hw::dev_read(fd, buf) < 0) { rc = -3; goto give; }

        if (buf->data[63] == 0) return -4;      // nachtraeglich eingebaut

        *sum = 0;
        for (int i = 0; i < 64; ++i) *sum += buf->data[i];
give:
        hw::buf_give(buf);
    }
close:
    hw::dev_close(fd);
unlock:
    hw::bus_unlock();
    return rc;
}

int main() {
    const int addrs[] = {1, 3, 5, 7};
    for (int i = 0; i < 4; ++i) {
        const int addr = addrs[i];
        int sum = 0;
        int rc = read_block(addr, &sum);
        std::printf("Adresse %d: rc=%d sum=%d\n", addr, rc, sum);
    }
    hw::report();
}
