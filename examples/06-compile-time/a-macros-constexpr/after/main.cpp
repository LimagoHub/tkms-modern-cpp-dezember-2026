// after: Dieselben Konstanten und Berechnungen als constexpr (C++11) und
// als Funktionen. Typen, Gueltigkeitsbereich, Pruefung zur Compilezeit.
#include <algorithm>
#include <cstddef>
#include <cstdio>

constexpr std::size_t header_size = 4;
constexpr std::size_t payload_size = 60;
constexpr std::size_t frame_size = header_size + payload_size;

static_assert(frame_size == 64, "ein Frame muss in einen DMA-Block passen");

constexpr auto square(int x) -> int { return x * x; }

static int reads = 0;
auto read_sensor() -> int { return 20 + ++reads; }

auto main() -> int {
    unsigned char ring[2 * frame_size];
    std::printf("Ringpuffer fuer 2 Frames: %zu Bytes (erwartet 128)\n", sizeof ring);

    int i = 3;
    int sq = square(i++);
    std::printf("square(i++) = %d, i = %d (erwartet 9 und 4)\n", sq, i);

    int peak = std::max(read_sensor(), 15);
    std::printf("std::max(read_sensor(), 15) = %d nach %d Lesevorgaengen (erwartet 21 nach 1)\n", peak, reads);

    static_assert(square(8) == 64, "zur Compilezeit berechnet");
}
