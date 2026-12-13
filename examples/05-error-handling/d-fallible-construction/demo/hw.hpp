// Simulierte Hardware-Schicht im C-Stil: Bus-Sperre, Geraete-Deskriptoren,
// Puffer aus einem festen Pool. Zaehlt, was belegt und nicht freigegeben ist.
#pragma once
#include <cstdio>

namespace hw {

struct Buffer { unsigned char data[64]; };

inline int& locks()   { static int n = 0; return n; }
inline int& fds()     { static int n = 0; return n; }
inline int& buffers() { static int n = 0; return n; }

inline void bus_lock()   { ++locks(); }
inline void bus_unlock() { --locks(); }

// Adresse 3 antwortet nicht.
inline int dev_open(int addr) {
    if (addr == 3) return -1;
    ++fds();
    return 10 + addr;
}
inline void dev_close(int) { --fds(); }

inline Buffer* pool()  { static Buffer p[4]; return p; }
inline bool* in_use()  { static bool u[4] = {}; return u; }

inline Buffer* buf_take() {
    for (int i = 0; i < 4; ++i)
        if (!in_use()[i]) { in_use()[i] = true; ++buffers(); return &pool()[i]; }
    return nullptr;
}
inline void buf_give(Buffer* b) { in_use()[b - pool()] = false; --buffers(); }

// Adresse 5 liefert einen Lesefehler, Adresse 7 Daten mit falscher Pruefsumme.
inline int dev_read(int fd, Buffer* b) {
    if (fd == 15) return -1;
    for (int i = 0; i < 64; ++i) b->data[i] = static_cast<unsigned char>(fd + i);
    if (fd == 17) b->data[63] = 0;
    return 64;
}

inline void report() {
    std::printf("belegt geblieben: Sperren %d, Deskriptoren %d, Puffer %d\n",
                locks(), fds(), buffers());
}

}  // namespace hw
