// after: std::array (C++11) behaelt seine Groesse, Span<T> (span.hpp) traegt
// Zeiger und Laenge zusammen. Jeder Teilbereich leitet seine Laenge ab.
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <numeric>
#include "span.hpp"

constexpr std::size_t frame_max = 32;
constexpr std::size_t header = 4;   // Frame: 4 Byte Kopf, Nutzdaten, 1 Byte Pruefsumme
using Frame = std::array<std::uint8_t, frame_max>;

auto clear_frame(Frame& frame) -> void { frame.fill(0); }

// Liefert den Teil des Puffers, der tatsaechlich empfangen wurde.
auto receive(Frame& frame) -> Span<std::uint8_t> {
    const std::array<std::uint8_t, 9> wire = {0xA5, 0x01, 0x00, 0x04, 10, 20, 30, 40, 100};
    std::memcpy(frame.data(), wire.data(), wire.size());
    return Span<std::uint8_t>{frame}.first(wire.size());
}

auto checksum_ok(Span<const std::uint8_t> frame) -> bool {
    if (frame.size() < header + 1) return false;
    const auto body = frame.subspan(header);              // Nutzdaten + Pruefsumme
    const auto payload = body.first(body.size() - 1);
    const unsigned sum = std::accumulate(payload.begin(), payload.end(), 0u);
    return (sum & 0xFFu) == body[body.size() - 1];
}

auto main() -> int {
    Frame frame;
    frame.fill(0x77);   // Reste des vorigen Frames

    clear_frame(frame);
    std::printf("nach clear_frame: Byte 12 = 0x%02X (erwartet 0x00)\n", frame[12]);

    const auto received = receive(frame);
    std::printf("Pruefsumme: %s (erwartet gueltig)\n",
                checksum_ok(received) ? "gueltig" : "falsch");
}
