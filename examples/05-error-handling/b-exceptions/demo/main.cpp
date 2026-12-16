// demo: Dieselbe Funktion mit Exceptions. Die Pruefungen stecken in den
// RAII-Huellen (raii.hpp), read_block enthaelt nur noch den Ablauf.
// Behandelt wird an der einen Stelle, die entscheiden kann, was zu tun ist.
// Die fachlichen Exceptions (errors.hpp) sagen ihr, was passiert ist.
// Braucht eingeschaltete Exceptions.
#include "raii.hpp"

auto checksum(int addr, const hw::Buffer& b) -> int {
    if (b.data[63] == 0) throw ChecksumError(addr, "Pruefsumme falsch");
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
    return checksum(addr, *buf);
}

// Nur Ablauf: alle Sensoren lesen und aufsummieren.
auto read_all(const int* addrs, int n) -> int {
    int total = 0;
    for (int i = 0; i < n; ++i) total += read_block(addrs[i]);
    return total;
}

struct Messung { const char* name; int addrs[3]; int n; int fremd; };

auto main() -> int {
    const Messung messungen[] = {
        {"gut",       {1, 2},    2, 0},
        {"mit 3",     {1, 3, 2}, 3, 0},   // 3 antwortet nicht
        {"mit 5",     {1, 5, 2}, 3, 0},   // 5 liefert Lesefehler
        {"mit 7",     {1, 7, 2}, 3, 0},   // 7 liefert falsche Pruefsumme
        {"Pool voll", {1, 2},    2, 4},   // jemand anderes haelt alle 4 Puffer
    };
    for (const Messung& m : messungen) {
        PoolBuffer fremd[4];
        for (int i = 0; i < m.fremd; ++i) fremd[i] = take_buffer();

        // Fehlerbehandlung: genau hier, und nur hier. Spezifisch vor allgemein.
        try {
            std::printf("%-9s: Summe %d\n", m.name, read_all(m.addrs, m.n));
        } catch (const ChecksumError& e) {
            std::printf("%-9s: Sensor %d, %s -> Messung wiederholen\n", m.name, e.address(), e.what());
        } catch (const SensorError& e) {
            std::printf("%-9s: Sensor %d, %s -> Sensor sperren, Wartung melden\n", m.name, e.address(), e.what());
        } catch (const BufferExhausted& e) {
            std::printf("%-9s: %s -> System ueberlastet, Messung verschieben\n", m.name, e.what());
        } catch (const MeasurementError& e) {   // spaeter hinzugekommene Fehlerarten
            std::printf("%-9s: %s -> Messung verwerfen\n", m.name, e.what());
        }
    }
    hw::report();
}
