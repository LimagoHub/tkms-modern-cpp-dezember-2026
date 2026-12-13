// after: Ein Frame besitzt seine Daten. Kopieren heisst wirklich kopieren,
// und die Lebensdauer der Daten ist die Lebensdauer des Frames.
#include <array>
#include <cstddef>
#include <cstdio>
#include <cstring>

static char rx_buf[32];

std::size_t receive(int msg) {
    return static_cast<std::size_t>(std::snprintf(rx_buf, sizeof rx_buf, "MSG %d", msg));
}

struct Frame { std::array<char, 32> data; std::size_t len; };

Frame make_frame(const char* src, std::size_t n) {
    Frame f{};
    std::memcpy(f.data.data(), src, n);
    f.len = n;
    return f;
}

int main() {
    Frame queue[3];
    for (int i = 0; i < 3; ++i) {
        std::size_t n = receive(i);
        queue[i] = make_frame(rx_buf, n);   // eigene Kopie der Daten
    }
    for (const Frame& f : queue)
        std::printf("%.*s\n", static_cast<int>(f.len), f.data.data());
    std::printf("sizeof(Frame) = %zu Bytes\n", sizeof(Frame));
}
