// before: Ein Ereignisprotokoll, das ein Sensor-Thread und der Hauptthread
// gemeinsam beschreiben. Gesperrt wird von Hand, wie mit pthread_mutex_lock
// oder einem RTOS-Mutex. Ein Fehlerpfad vergisst das Freigeben.
#include <stdio.h>
#include "os_api.hpp"

#define LOG_SIZE 16
#define LOCK_TIMEOUT_MS 100

static os_mutex* g_log_lock = 0;   // schuetzt g_entries und g_count
static int g_entries[LOG_SIZE];
static int g_count = 0;

/* 0: protokolliert, -1: Wert ungueltig, -2: Sperre nicht frei. */
static int log_value(int value) {
    if (os_mutex_lock(g_log_lock, LOCK_TIMEOUT_MS) != 0)
        return -2;
    if (value < 0)
        return -1;                       // Fehlerpfad: Sperre bleibt belegt
    g_entries[g_count % LOG_SIZE] = value;
    ++g_count;
    os_mutex_unlock(g_log_lock);
    return 0;
}

static void report(const char* who, int value, int rc) {
    if (rc == 0)       printf("%-7s Wert %d protokolliert\n", who, value);
    else if (rc == -1) printf("%-7s Wert %d abgelehnt\n", who, value);
    else               printf("%-7s Wert %d verloren: Sperre nach %d ms nicht frei\n",
                              who, value, LOCK_TIMEOUT_MS);
}

static void sensor_thread(void*) {
    report("sensor:", 7, log_value(7));
}

int main() {
    g_log_lock = os_mutex_create();
    report("main:", 5, log_value(5));
    report("main:", -1, log_value(-1));

    os_thread sensor = os_thread_create(sensor_thread, 0);
    os_thread_join(sensor);

    printf("Eintraege: %d (erwartet 2)\n", g_count);
    os_mutex_destroy(g_log_lock);
    return 0;
}
