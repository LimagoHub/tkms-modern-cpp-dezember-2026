// before: C++98-Stil. Ein Frame haelt nur Zeiger und Laenge, damit beim
// Einreihen nichts kopiert wird. Alle Frames zeigen in denselben
// Empfangspuffer des Treibers.
#include <cstddef>
#include <cstdio>
#include <deque>

static char rx_buf[32];   // Empfangspuffer des Treibers, wird wiederverwendet

// Simuliert den Empfang: schreibt Nachricht Nummer msg in rx_buf.
std::size_t receive(int msg) {
    return static_cast<std::size_t>(std::snprintf(rx_buf, sizeof rx_buf, "MSG %d", msg));
}

class Frame {
public:
    Frame(const char* data, std::size_t len) : data_(data), len_(len) {}
    const char* data() const { return data_; }
    std::size_t size() const { return len_; }

private:
    const char* data_;   // zeigt auf die Daten, kopiert sie nicht
    std::size_t len_;
};

int main() {
    std::deque<Frame> queue;
    for (int i = 0; i < 3; ++i) {
        std::size_t n = receive(i);
        queue.push_back(Frame(rx_buf, n));
    }
    for (std::deque<Frame>::const_iterator it = queue.begin(); it != queue.end(); ++it)
        std::printf("%.*s\n", static_cast<int>(it->size()), it->data());
}
