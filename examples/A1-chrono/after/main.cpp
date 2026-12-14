// A1 chrono, after: Die Einheit ist Teil des Typs. Verlustfreie Umrechnung
// geschieht implizit, verlustbehaftete nur mit duration_cast.
#include <chrono>
#include <cstdio>
#include <thread>

using namespace std::chrono_literals;   // 5s, 200ms: ab C++14

auto wait_for_device(std::chrono::milliseconds timeout) -> bool {
    std::printf("warte %lld ms auf das Geraet\n", static_cast<long long>(timeout.count()));
    return timeout > 0ms;
}

struct PortConfig {
    std::chrono::seconds read_timeout;
    std::chrono::milliseconds retry_delay;
};

auto main() -> int {
    PortConfig cfg{5s, 200ms};

    wait_for_device(cfg.read_timeout);   // s -> ms: verlustfrei, 5000 ms
    // wait_for_device(5);               // baut nicht: 5 was?
    // std::chrono::seconds s = cfg.retry_delay;   // baut nicht: ms -> s verliert
    const auto s = std::chrono::duration_cast<std::chrono::seconds>(cfg.retry_delay);
    std::printf("retry_delay ausdruecklich abgeschnitten: %lld s\n",
                static_cast<long long>(s.count()));

    // steady_clock ist monoton: zum Messen. system_clock ist die Wanduhr: fuer Zeitstempel.
    const auto start = std::chrono::steady_clock::now();
    std::this_thread::sleep_for(cfg.retry_delay);
    const std::chrono::duration<double, std::milli> elapsed =
        std::chrono::steady_clock::now() - start;   // nach double: implizit erlaubt
    std::printf("Dauer: %.1f ms\n", elapsed.count());
}
