// before: C++98-Stil. Ergebnis per Referenz-Out-Parameter, damit bei der
// Rueckgabe nichts kopiert wird. Stats belegt sich im Konstruktor vor, aber
// nur einmal: compute_stats verlaesst sich darauf, dass out frisch ist.
#include <cstdio>
#include <stdint.h>

struct Stats {
    Stats() : min(32767), max(-32768), sum(0), count(0) {}
    int min;
    int max;
    long sum;
    int count;
};

void compute_stats(const int16_t* samples, int n, Stats& out) {
    for (int i = 0; i < n; ++i) {
        if (samples[i] < out.min) out.min = samples[i];
        if (samples[i] > out.max) out.max = samples[i];
        out.sum += samples[i];
        ++out.count;
    }
}

int main() {
    const int16_t block1[] = {12, 15, 11, 14};
    const int16_t block2[] = {20, 22, 21, 23};

    Stats s;
    compute_stats(block1, 4, s);
    std::printf("Block 1: min=%d max=%d mittel=%ld\n", s.min, s.max, s.sum / s.count);

    compute_stats(block2, 4, s);   // s wird wiederverwendet
    std::printf("Block 2: min=%d max=%d mittel=%ld\n", s.min, s.max, s.sum / s.count);
}
