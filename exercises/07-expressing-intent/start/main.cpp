// Uebung 07, Start: Das Ereignisprotokoll eines Geraets auswerten.
// C-Array, Zeiger plus Anzahl, Indexschleifen. Ein Ergebnis ist falsch.
#include <stdint.h>
#include <cstdio>

struct Event {
    uint32_t time_ms;
    uint16_t code;       // Bit 15 gesetzt: Fehler
    uint16_t duration;   // Ausfallzeit in ms, nur bei Fehlern
};

const uint16_t ERROR_BIT = 0x8000;
const int LOG_MAX = 10;

int count_errors(const Event* ev, int n) {
    int c = 0;
    for (int i = 0; i < n; ++i)
        if (ev[i].code & ERROR_BIT) ++c;
    return c;
}

unsigned total_downtime(const Event* ev, int n) {
    unsigned sum = 0;
    for (int i = 0; i < n; ++i)
        if (ev[i].code & ERROR_BIT) sum += ev[i].duration;
    return sum;
}

bool in_order(const Event* ev, int n) {
    for (int i = 1; i < n; ++i)
        if (ev[i].time_ms < ev[i - 1].time_ms) return false;
    return true;
}

// Index des letzten Fehlers, -1 wenn keiner.
int last_error(const Event* ev, int n) {
    for (int i = n; i > 0; --i)
        if (ev[i].code & ERROR_BIT) return i;
    return -1;
}

int main() {
    // Ringspeicher des Geraets: 8 gueltige Eintraege, dahinter alte Reste.
    Event log[LOG_MAX] = {
        {100, 0x8001, 40}, {250, 0x0002, 0}, {300, 0x0003, 0}, {420, 0x8004, 15},
        {500, 0x0001, 0},  {610, 0x0002, 0}, {700, 0x0005, 0}, {820, 0x0003, 0},
        {90,  0x8009, 99}, {95,  0x0001, 0}};
    const int n = 8;

    std::printf("Fehler:        %d\n", count_errors(log, n));
    std::printf("Ausfallzeit:   %u ms\n", total_downtime(log, n));
    std::printf("zeitlich sortiert: %s\n", in_order(log, n) ? "ja" : "nein");
    std::printf("letzter Fehler: Index %d\n", last_error(log, n));
}
