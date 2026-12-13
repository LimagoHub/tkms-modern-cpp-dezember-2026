// before: Ein Thread ist eine Ressource wie ein Dateihandle. Wer ihn
// startet, muss ihn einsammeln (join). Ein Fehlerpfad vergisst es.
#include <stdio.h>
#include "os_api.hpp"

#define SAMPLES_PER_RUN 20

struct Capture {
    int samples;
};

static void capture_worker(void* arg) {
    Capture* c = (Capture*)arg;
    for (int i = 0; i < SAMPLES_PER_RUN; ++i)
        ++c->samples;
}

/* 0: ok, -1: Thread nicht gestartet, -2: Sensor nicht bereit. */
static int run_capture(Capture* c, bool sensor_ok) {
    os_thread worker = os_thread_create(capture_worker, c);
    if (worker < 0)
        return -1;
    if (!sensor_ok)
        return -2;                       // Fehlerpfad: kein os_thread_join
    os_thread_join(worker);
    return 0;
}

// Global, nicht auf dem Stack von run_capture: Sonst liefe der vergessene
// Thread auf totem Speicher weiter (Baustein 08).
static Capture g_runs[2];

int main() {
    int rc = run_capture(&g_runs[0], true);
    printf("Lauf 1: %d, %d Messwerte\n", rc, g_runs[0].samples);
    rc = run_capture(&g_runs[1], false);
    printf("Lauf 2: %d (Sensor nicht bereit)\n", rc);
    printf("Offene Thread-Handles: %d (erwartet 0)\n", os_thread_open_handles());
    return 0;
}
