// before: Zwei Erfassungs-Threads zaehlen Messwerte in einem gemeinsamen
// Zaehler. volatile soll dafuer sorgen, dass "nichts wegoptimiert wird".
// Das tut es auch, aber ++ ist Lesen, Addieren, Schreiben: drei Schritte,
// zwischen die der andere Thread kommen kann.
#include <stdio.h>
#include "os_api.hpp"

#define SAMPLES_PER_CHANNEL 1000000

static volatile unsigned long g_samples = 0;

static void acquire_channel(void*) {
    for (int i = 0; i < SAMPLES_PER_CHANNEL; ++i)
        ++g_samples;                     // data race: undefined behavior
}

int main() {
    os_thread ch1 = os_thread_create(acquire_channel, 0);
    os_thread ch2 = os_thread_create(acquire_channel, 0);
    os_thread_join(ch1);
    os_thread_join(ch2);
    printf("Messwerte: %lu (erwartet %lu)\n", g_samples,
           2UL * SAMPLES_PER_CHANNEL);
    return 0;
}
