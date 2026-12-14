// demo: Dieselbe Funktion mit Exceptions. Die Pruefungen stecken in den
// RAII-Huellen (raii.hpp), read_block enthaelt nur noch den Ablauf.
// Behandelt wird an der einen Stelle, die entscheiden kann, was zu tun ist.
// Braucht eingeschaltete Exceptions.
#include "raii.hpp"

auto checksum(const hw::Buffer& b) -> int {
    if (b.data[63] == 0) throw std::runtime_error("Pruefsumme falsch");
    int sum = 0;
    for (unsigned char c : b.data) sum += c;
    return sum;
}

// Nur Ablauf, keine Fehlerbehandlung.
auto read_block(int addr) -> int {
    BusLock lock;
    Device dev{addr};
    PoolBuffer buf = take_buffer();
    dev.read(*buf);
    return checksum(*buf);
}

// Nur Ablauf: alle Sensoren lesen und aufsummieren.
auto read_all(const int* addrs, int n) -> int {
    int total = 0;
    for (int i = 0; i < n; ++i) total += read_block(addrs[i]);
    return total;
}

auto main() -> int {
    const int good[] = {1, 2};
    const int bad[]  = {1, 5, 2};

    // Fehlerbehandlung: genau hier, und nur hier.
    try {
        std::printf("gute Sensoren: Summe %d\n", read_all(good, 2));
        std::printf("alle Sensoren: Summe %d\n", read_all(bad, 3));
    } catch (const std::exception& e) {
        std::printf("Abbruch: %s\n", e.what());
    }
    hw::report();
}
