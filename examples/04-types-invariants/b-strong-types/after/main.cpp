// after: Einheit und Bedeutung stecken im Typ. std::chrono rechnet die
// Einheiten um, eigene kleine Typen verhindern das Vertauschen.
#include <chrono>
#include <cstdio>

using std::chrono::milliseconds;

auto set_timeout(milliseconds timeout) -> void {     // std::chrono: C++11
    std::printf("  Timeout: %lld ms\n", static_cast<long long>(timeout.count()));
}

struct Channel { explicit Channel(int v) : value{v} {} int value; };
struct Gain    { explicit Gain(int v) : value{v} {} int value; };

auto configure(Channel channel, Gain gain) -> void {
    std::printf("  Kanal %d mit Verstaerkung %d\n", channel.value, gain.value);
}

auto main() -> int {
    using namespace std::chrono_literals;     // 2s, 500ms: C++14
    const auto watchdog = 2s;
    set_timeout(watchdog);                    // seconds -> milliseconds, verlustfrei
    // set_timeout(2);                        // Fehler: int ist keine Dauer

    const Gain gain{8};
    const Channel channel{1};
    configure(channel, gain);
    // configure(gain, channel);              // Fehler: vertauscht
}
