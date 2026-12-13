// Uebung 08, Start: Ein Telemetrie-Modul im C++98-Stil. Im Debug-Build
// stimmen alle drei Werte, im Release-Build nicht. Drei Stellen mit
// undefined behavior, jede von einer anderen Art.
#include <algorithm>
#include <climits>
#include <cstdio>
#include <stdint.h>

// Laufzeitzaehler in Millisekunden. advance liefert false, wenn er
// ueberlaufen wuerde.
class Uptime {
public:
    explicit Uptime(int start_ms) : ms_(start_ms) {}
    bool advance(int step_ms) {
        const int next = ms_ + step_ms;
        if (next < ms_) return false;
        ms_ = next;
        return true;
    }
    int ms() const { return ms_; }

private:
    int ms_;
};

// Kurztelegramm: Kennung und Messwert teilen sich ein 32-Bit-Wort.
// Erst die Kennung, dann der Messwert darueber; gesendet wird das Wort.
uint32_t encode(uint32_t* word, float* value, float v) {
    *word = 0x5A5A5A5Au;
    *value = v;
    return *word;
}

struct Config {
    int limit;
};

Config load_config() {   // z. B. aus dem Flash
    Config c;
    c.limit = 30;
    return c;
}

int main() {
    Uptime uptime(INT_MAX - 100);
    const bool ok = uptime.advance(500);
    std::printf("Zaehler weitergezaehlt: %s, Stand %d (erwartet nein, 2147483547)\n",
                ok ? "ja" : "nein", uptime.ms());

    uint32_t slot = 0;
    const uint32_t sent = encode(&slot, reinterpret_cast<float*>(&slot), 2.0f);
    std::printf("Telegramm: 0x%08X (erwartet 0x40000000)\n", static_cast<unsigned>(sent));

    const int& limit = std::max(load_config().limit, 25);   // der groessere Wert
    int history[8];
    for (int i = 0; i < 8; ++i) history[i] = i;
    std::printf("Grenzwert: %d (erwartet 30), history[7] = %d\n", limit, history[7]);
}
