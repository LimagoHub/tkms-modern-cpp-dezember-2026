// after: Was nicht geteilt wird, braucht keine Sperre. Jeder Kanal zaehlt
// in seiner eigenen Variablen und meldet das Ergebnis einmal, unter einer
// Sperre, an den gemeinsamen Zaehler.
//
// std::atomic<unsigned long> (C++11) mit ++ waere auch korrekt, kostet
// aber zwei Millionen gesperrte Befehle. Atomics und das Speichermodell
// gehoeren nicht in diesen Ueberblick.
#include <cstdio>
#include <mutex>
#include <thread>

constexpr unsigned long samples_per_channel{1000000};

class SampleTotal {
public:
    auto add(unsigned long n) -> void {
        std::lock_guard<std::mutex> lock{m_};
        total_ += n;
    }
    auto value() const -> unsigned long {
        std::lock_guard<std::mutex> lock{m_};
        return total_;
    }
private:
    mutable std::mutex m_;
    unsigned long total_{0};
};

auto acquire_channel(SampleTotal& total) -> void {
    unsigned long local{0};              // gehoert nur diesem Thread
    for (unsigned long i = 0; i < samples_per_channel; ++i)
        ++local;
    total.add(local);                    // einmal teilen, unter der Sperre
}

auto main() -> int {
    SampleTotal total;
    std::thread ch1{acquire_channel, std::ref(total)};
    std::thread ch2{acquire_channel, std::ref(total)};
    ch1.join();
    ch2.join();
    std::printf("Messwerte: %lu (erwartet %lu)\n", total.value(),
                2 * samples_per_channel);
}
