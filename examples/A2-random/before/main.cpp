// A2 random, before: rand() % N. Kleiner Wertebereich, Modulo-Verzerrung,
// globaler Zustand, den jede Bibliotheksfunktion mitbenutzen darf.
#include <cstdio>
#include <cstdlib>
#include <ctime>

int main() {
    std::srand(static_cast<unsigned>(std::time(nullptr)));
    std::printf("RAND_MAX = %d\n", RAND_MAX);   // MSVC und MinGW: 32767

    // Jitter fuer Wiederholversuche: 0 bis 19999 us, gleichverteilt gewuenscht.
    int lower = 0, upper = 0;
    for (int i = 0; i < 1000000; ++i) {
        const int jitter_us = std::rand() % 20000;
        if (jitter_us < 10000) ++lower; else ++upper;
    }
    std::printf("untere Haelfte: %d  obere Haelfte: %d\n", lower, upper);
}
