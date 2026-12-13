// Simulierte Betriebssystem-API. Sie steht fuer pthread, Win32 oder die
// Thread- und Mutex-Funktionen eines RTOS und hat deren C-Schnittstelle:
// Funktionszeiger mit void*, Handles als int, Sperren mit Zeitablauf.
//
// Nicht Teil des Beispiels, bitte nicht aendern. Intern ist sie mit C++11
// umgesetzt, damit sie mit MinGW und MSVC gleich baut. C++98 selbst kennt
// keine Threads.
#ifndef OS_API_HPP
#define OS_API_HPP

#include <chrono>
#include <condition_variable>
#include <mutex>
#include <thread>
#include <vector>

// Sperre mit Zeitablauf, wie ein RTOS-Mutex. Wer sie haelt, ist nicht
// vermerkt; das Freigeben durch einen anderen Thread ist also erlaubt.
struct os_mutex {
    std::mutex m;
    std::condition_variable cv;
    bool locked{false};
};

inline os_mutex* os_mutex_create() { return new os_mutex; }
inline void os_mutex_destroy(os_mutex* mx) { delete mx; }

// 0 bei Erfolg, -1 wenn die Sperre nach timeout_ms noch belegt ist.
inline int os_mutex_lock(os_mutex* mx, unsigned timeout_ms) {
    std::unique_lock<std::mutex> lock{mx->m};
    if (!mx->cv.wait_for(lock, std::chrono::milliseconds{timeout_ms},
                         [mx] { return !mx->locked; }))
        return -1;
    mx->locked = true;
    return 0;
}

inline void os_mutex_unlock(os_mutex* mx) {
    { std::lock_guard<std::mutex> lock{mx->m}; mx->locked = false; }
    mx->cv.notify_one();
}

typedef void (*os_thread_fn)(void*);
typedef int os_thread;   // Handle, -1 bei Fehler

namespace os_detail {
// Ein echtes Betriebssystem haelt nicht eingesammelte Threads bis zum
// Prozessende fest. Der Simulator sammelt sie am Programmende ein, damit
// das Programm sauber endet.
struct Registry {
    std::vector<std::thread> threads;
    ~Registry() { for (auto& t : threads) if (t.joinable()) t.join(); }
};
inline Registry& registry() { static Registry r; return r; }
}  // namespace os_detail

// Nur aus dem Hauptthread aufrufen.
inline os_thread os_thread_create(os_thread_fn fn, void* arg) {
    auto& threads = os_detail::registry().threads;
    threads.emplace_back(fn, arg);
    return static_cast<os_thread>(threads.size()) - 1;
}

inline void os_thread_join(os_thread h) { os_detail::registry().threads.at(h).join(); }

// Anzahl gestarteter, aber nicht eingesammelter Threads.
inline int os_thread_open_handles() {
    int n = 0;
    for (const auto& t : os_detail::registry().threads) if (t.joinable()) ++n;
    return n;
}

#endif
