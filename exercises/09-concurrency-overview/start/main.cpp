// Uebung 09: Messwerterfassung mit zwei Kanaelen, im C++98-Stil gegen die
// Betriebssystem-API in os_api.hpp. os_api.hpp bleibt unveraendert.
#include <stdio.h>
#include "os_api.hpp"

#define SAMPLES_PER_CHANNEL 1000000
#define EVENT_EVERY 250000               // 4 Ereignisse je Kanal
#define LOCK_TIMEOUT_MS 20

/* ---- Ereignisprotokoll ---------------------------------------------- */

static os_mutex* g_event_lock = 0;       // schuetzt g_events und g_event_count
static int g_events[32];
static int g_event_count = 0;

/* 0: protokolliert, -1: Code ungueltig, -2: Sperre nicht frei. */
static int log_event(int code) {
    if (os_mutex_lock(g_event_lock, LOCK_TIMEOUT_MS) != 0)
        return -2;
    if (code < 0)
        return -1;
    g_events[g_event_count % 32] = code;
    ++g_event_count;
    os_mutex_unlock(g_event_lock);
    return 0;
}

/* ---- Erfassung ------------------------------------------------------ */

static volatile unsigned long g_total = 0;   // alle Messwerte beider Kanaele

struct Channel {
    int id;
    int events_lost;
};

static void sample_channel(void* arg) {
    Channel* ch = (Channel*)arg;
    for (int i = 0; i < SAMPLES_PER_CHANNEL; ++i) {
        ++g_total;
        if (i % EVENT_EVERY == 0 && log_event(ch->id * 100 + i / EVENT_EVERY) != 0)
            ++ch->events_lost;
    }
}

static Channel g_channels[2];

/* 0: ok, -1: Thread nicht gestartet, -2: Kanal 2 nicht bereit. */
static int run_acquisition(bool channel2_ok) {
    g_channels[0].id = 1;
    g_channels[0].events_lost = 0;
    os_thread t1 = os_thread_create(sample_channel, &g_channels[0]);
    if (t1 < 0)
        return -1;
    if (!channel2_ok)
        return -2;
    g_channels[1].id = 2;
    g_channels[1].events_lost = 0;
    os_thread t2 = os_thread_create(sample_channel, &g_channels[1]);
    if (t2 < 0)
        return -1;
    os_thread_join(t1);
    os_thread_join(t2);
    return 0;
}

/* ---- Ablauf --------------------------------------------------------- */

int main() {
    g_event_lock = os_mutex_create();

    printf("Selbsttest: %d (erwartet -1, Code ungueltig)\n", log_event(-1));

    int rc = run_acquisition(true);
    printf("Lauf 1: %d, Messwerte %lu (erwartet 2000000)\n", rc, g_total);
    printf("Lauf 1: Ereignisse %d protokolliert, %d verloren (erwartet 8, 0)\n",
           g_event_count, g_channels[0].events_lost + g_channels[1].events_lost);

    rc = run_acquisition(false);
    printf("Lauf 2: %d (Kanal 2 nicht bereit), offene Thread-Handles: %d (erwartet 0)\n",
           rc, os_thread_open_handles());
    return 0;
}
