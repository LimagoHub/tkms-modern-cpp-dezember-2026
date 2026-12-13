// Simulierte Geraeteschicht wie eine C-API: open liefert einen Deskriptor,
// close gibt ihn frei. Zaehlt offene Deskriptoren und Fehlbedienungen.
#pragma once
#include <cstdio>
#include <cstring>

namespace dev {

const int max_fd = 16;
inline bool* open_table() { static bool t[max_fd] = {}; return t; }
inline int& open_count()  { static int n = 0; return n; }
inline int& error_count() { static int n = 0; return n; }

inline int open(const char* name) {
    bool* t = open_table();
    for (int fd = 3; fd < max_fd; ++fd)
        if (!t[fd]) {
            t[fd] = true; ++open_count();
            std::printf("  open(%s) -> fd %d\n", name, fd);
            return fd;
        }
    return -1;
}

inline void close(int fd) {
    bool* t = open_table();
    if (fd < 0 || fd >= max_fd || !t[fd]) {
        std::printf("  FEHLER: close(%d) auf nicht offenem Deskriptor\n", fd);
        ++error_count();
        return;
    }
    t[fd] = false; --open_count();
    std::printf("  close(fd %d)\n", fd);
}

// Ein Geraet antwortet, wenn sein Name nicht mit "x" beginnt.
inline bool ping(int fd, const char* name) { return fd >= 0 && name[0] != 'x'; }

inline void report() {
    std::printf("offene Deskriptoren: %d, Fehlbedienungen: %d\n", open_count(), error_count());
}

}  // namespace dev
