// Simulierte Geraeteschicht wie eine C-API: open liefert einen Deskriptor,
// close gibt ihn frei. Zaehlt offene Deskriptoren und Fehlbedienungen.
#pragma once
#include <cstdio>
#include <cstring>

namespace dev {

const int max_fd = 16;
inline auto open_table() -> bool* { static bool t[max_fd] = {}; return t; }
inline auto open_count() -> int&  { static int n = 0; return n; }
inline auto error_count() -> int& { static int n = 0; return n; }

inline auto open(const char* name) -> int {
    bool* t = open_table();
    for (int fd = 3; fd < max_fd; ++fd)
        if (!t[fd]) {
            t[fd] = true; ++open_count();
            std::printf("  open(%s) -> fd %d\n", name, fd);
            return fd;
        }
    return -1;
}

inline auto close(int fd) -> void {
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
inline auto ping(int fd, const char* name) -> bool { return fd >= 0 && name[0] != 'x'; }

inline auto report() -> void {
    std::printf("offene Deskriptoren: %d, Fehlbedienungen: %d\n", open_count(), error_count());
}

}  // namespace dev
