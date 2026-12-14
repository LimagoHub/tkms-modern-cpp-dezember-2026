// Simulierte Hardware-Schicht im C-Stil: Bus-Sperre, Geraete-Deskriptoren,
// Puffer aus einem festen Pool. Zaehlt, was belegt und nicht freigegeben ist.
#pragma once
#include <cstdio>

namespace hw {

struct Buffer { unsigned char data[64]; };

inline auto locks() -> int&   { static int n = 0; return n; }
inline auto fds() -> int&     { static int n = 0; return n; }
inline auto buffers() -> int& { static int n = 0; return n; }

inline auto bus_lock() -> void   { ++locks(); }
inline auto bus_unlock() -> void { --locks(); }

// Adresse 3 antwortet nicht.
inline auto dev_open(int addr) -> int {
    if (addr == 3) return -1;
    ++fds();
    return 10 + addr;
}
inline auto dev_close(int) -> void { --fds(); }

inline auto pool() -> Buffer*  { static Buffer p[4]; return p; }
inline auto in_use() -> bool*  { static bool u[4] = {}; return u; }

inline auto buf_take() -> Buffer* {
    for (int i = 0; i < 4; ++i)
        if (!in_use()[i]) { in_use()[i] = true; ++buffers(); return &pool()[i]; }
    return nullptr;
}
inline auto buf_give(Buffer* b) -> void { in_use()[b - pool()] = false; --buffers(); }

// Adresse 5 liefert einen Lesefehler, Adresse 7 Daten mit falscher Pruefsumme.
inline auto dev_read(int fd, Buffer* b) -> int {
    if (fd == 15) return -1;
    for (int i = 0; i < 64; ++i) b->data[i] = static_cast<unsigned char>(fd + i);
    if (fd == 17) b->data[63] = 0;
    return 64;
}

inline auto report() -> void {
    std::printf("belegt geblieben: Sperren %d, Deskriptoren %d, Puffer %d\n",
                locks(), fds(), buffers());
}

}  // namespace hw
