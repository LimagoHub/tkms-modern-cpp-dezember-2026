// before: Alles ist int. Einheit und Bedeutung stehen im Parameternamen,
// und der Aufrufer sieht den Parameternamen nicht.
#include <cstdio>

// timeout in Millisekunden
void set_timeout(int timeout) { std::printf("  Timeout: %d ms\n", timeout); }

// channel 0..3, gain 1..16
void configure(int channel, int gain) {
    std::printf("  Kanal %d mit Verstaerkung %d\n", channel, gain);
}

int main() {
    const int watchdog_seconds = 2;
    set_timeout(watchdog_seconds);       // gemeint: 2 Sekunden

    const int gain = 8;
    const int channel = 1;
    configure(gain, channel);            // vertauscht
}
