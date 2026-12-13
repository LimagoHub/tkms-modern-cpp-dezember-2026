// A3 async, before: Ergebnis und Fehler ueber globale Variablen aus dem
// Thread heraus. Wer wann lesen darf, regelt nur die Reihenfolge im Code.
#include <cstdio>
#include <thread>

unsigned checksum_result = 0;
bool checksum_ok = false;

void compute_checksum(const unsigned char* data, int n) {
    if (n <= 0) { checksum_ok = false; return; }   // Fehler: nur ein bool, kein Grund
    unsigned sum = 0;
    for (int i = 0; i < n; ++i) sum += data[i];
    checksum_result = sum;
    checksum_ok = true;
}

int main() {
    unsigned char block[4096];
    for (unsigned char& b : block) b = 0x5A;

    std::thread worker(compute_checksum, block, 4096);

    // Hier vor join() zu lesen ist ein Data Race (undefined behavior),
    // auch wenn es meistens "funktioniert".
    std::printf("vorher gelesen: ok=%d summe=%u\n", checksum_ok, checksum_result);

    worker.join();   // vergessen -> std::terminate im Destruktor von std::thread
    std::printf("nach join:     ok=%d summe=%u\n", checksum_ok, checksum_result);
}
