// after: Der Thread gehoert einem Objekt, und dessen Destruktor sammelt ihn
// ein. std::thread allein reicht dafuer nicht: Sein Destruktor ruft
// std::terminate, wenn der Thread noch nicht eingesammelt ist. C++20 hat
// dafuer std::jthread; in C++11 bis 17 schreibt man die Klasse selbst.
#include <cstdio>
#include <thread>
#include <utility>

class JoiningThread {
public:
    // Uebernimmt einen fertigen Thread. Ab hier ist die Huelle fuer das
    // join zustaendig, wie ein unique_ptr fuer das delete.
    explicit JoiningThread(std::thread t) : t_{std::move(t)} {}
    ~JoiningThread() { if (t_.joinable()) t_.join(); }

    // Verschieben ja, Kopieren nein. Copy-Operationen sind durch den
    // Move-Konstruktor geloescht, die Move-Zuweisung wird nicht erzeugt.
    JoiningThread(JoiningThread&&) noexcept = default;
private:
    std::thread t_;
};

constexpr int samples_per_run{20};

struct Capture {
    int samples{0};
};

enum class CaptureResult { ok, sensor_not_ready };

auto run_capture(Capture& c, bool sensor_ok) -> CaptureResult {
    JoiningThread worker{std::thread{[&c] {
        for (int i = 0; i < samples_per_run; ++i) ++c.samples;
    }}};
    if (!sensor_ok)
        return CaptureResult::sensor_not_ready;   // worker wird eingesammelt
    return CaptureResult::ok;                     // hier auch
}

auto main() -> int {
    Capture run1;
    const auto rc1 = run_capture(run1, true);
    std::printf("Lauf 1: %s, %d Messwerte\n",
                rc1 == CaptureResult::ok ? "ok" : "Fehler", run1.samples);

    Capture run2;                                 // auf dem Stack: jetzt sicher
    const auto rc2 = run_capture(run2, false);
    std::printf("Lauf 2: %s, Thread eingesammelt, %d Messwerte verworfen\n",
                rc2 == CaptureResult::ok ? "ok" : "Sensor nicht bereit", run2.samples);
}
