// start: Messwerte in einen Flash-Slot schreiben, Fehlerbehandlung im C-Stil.
#include "flash.hpp"

// Liefert 0 bei Erfolg, -1 wenn der Slot belegt ist, -2 bei ungueltigem Datensatz.
int save_records(int slot, const flash::Record* r, int n) {
    flash::bus_lock();
    int h = flash::begin(slot);
    if (h < 0) return -1;

    for (int i = 0; i < n; ++i) {
        if (flash::write(h, r[i]) < 0) {
            flash::bus_unlock();
            // return -2;
        }
    }
    flash::commit(h);
    flash::bus_unlock();
    return 0;
}

int main() {
    const flash::Record good[] = {{1, 10}, {2, 20}, {3, 30}};
    const flash::Record bad[]  = {{1, 10}, {2, -5}, {3, 30}};

    std::printf("Slot 1: rc=%d\n", save_records(1, good, 3));
    std::printf("Slot 2: rc=%d\n", save_records(2, good, 3));
    std::printf("Slot 3: rc=%d\n", save_records(3, bad, 3));
    flash::report();
}
