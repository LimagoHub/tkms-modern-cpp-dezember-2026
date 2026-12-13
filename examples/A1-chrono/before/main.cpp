// A1 chrono, before: Zeiten als nackte int. Die Einheit steht nur im Kommentar.
#include <cstdio>
#include <ctime>

// timeout in Millisekunden
bool wait_for_device(int timeout) {
    std::printf("warte %d ms auf das Geraet\n", timeout);
    return timeout > 0;
}

struct PortConfig {
    int read_timeout;   // Sekunden
    int retry_delay;    // Millisekunden
};

int main() {
    PortConfig cfg{5, 200};

    wait_for_device(cfg.read_timeout);          // gemeint: 5 s, ankommt: 5 ms
    wait_for_device(cfg.read_timeout * 1000);   // richtig, aber nur durch Disziplin
    wait_for_device(cfg.retry_delay / 1000);    // 0: still abgeschnitten

    // Messen mit der Wanduhr: Sekundenaufloesung, und die Uhr darf springen
    // (NTP, Sommerzeit, Benutzer stellt die Zeit).
    std::time_t start = std::time(nullptr);
    wait_for_device(cfg.retry_delay);
    std::time_t end = std::time(nullptr);
    std::printf("Dauer: %ld s\n", static_cast<long>(end - start));
}
