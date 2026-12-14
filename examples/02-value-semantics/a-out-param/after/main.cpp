// after: Das Ergebnis ist ein Wert. Die Funktion legt ihn selbst an und
// belegt ihn vor, der Aufrufer kann nichts mehr falsch vorbereiten.
#include <cstdint>
#include <cstdio>

struct Stats { int min; int max; long sum; int count; };

auto compute_stats(const std::int16_t* samples, int n) -> Stats {
    Stats s{32767, -32768, 0, 0};
    for (int i = 0; i < n; ++i) {
        if (samples[i] < s.min) s.min = samples[i];
        if (samples[i] > s.max) s.max = samples[i];
        s.sum += samples[i];
        ++s.count;
    }
    return s;
}

auto main() -> int {
    const std::int16_t block1[] = {12, 15, 11, 14};
    const std::int16_t block2[] = {20, 22, 21, 23};

    const Stats s1 = compute_stats(block1, 4);
    std::printf("Block 1: min=%d max=%d mittel=%ld\n", s1.min, s1.max, s1.sum / s1.count);

    const Stats s2 = compute_stats(block2, 4);
    std::printf("Block 2: min=%d max=%d mittel=%ld\n", s2.min, s2.max, s2.sum / s2.count);
}
