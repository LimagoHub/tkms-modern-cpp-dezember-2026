// after: Einheit und Bedeutung stecken im Typ. std::chrono rechnet die
// Einheiten um, eigene kleine Typen verhindern das Vertauschen.
#include <chrono>
#include <cstdio>

using std::chrono::milliseconds;

void set_timeout(milliseconds timeout) {     // std::chrono: C++11
    std::printf("  Timeout: %lld ms\n", static_cast<long long>(timeout.count()));
}

struct Channel { explicit Channel(int v) : value{v} {} int value; };
struct Gain    { explicit Gain(int v) : value{v} {} int value; };

void configure(Channel channel, Gain gain) {
    std::printf("  Kanal %d mit Verstaerkung %d\n", channel.value, gain.value);
}

int main() {
    using namespace std::chrono_literals;     // 2s, 500ms: C++14
    const auto watchdog = 2s;
    set_timeout(watchdog);                    // seconds -> milliseconds, verlustfrei
    // set_timeout(2);                        // Fehler: int ist keine Dauer

    const Gain gain{8};
    const Channel channel{1};
    configure(channel, gain);
    // configure(gain, channel);              // Fehler: vertauscht
}
