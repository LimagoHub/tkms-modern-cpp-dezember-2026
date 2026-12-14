// after: Daten und Sperre sind ein Objekt, und die Sperre ist ein Objekt
// mit Lebensdauer. std::lock_guard (C++11) gibt im Destruktor frei, auf
// jedem Weg aus der Funktion.
#include <array>
#include <cstddef>
#include <cstdio>
#include <mutex>
#include <thread>

class EventLog {
public:
    auto add(int value) -> bool {
        std::lock_guard<std::mutex> lock{m_};
        if (value < 0) return false;        // Sperre wird trotzdem freigegeben
        entries_[count_ % entries_.size()] = value;
        ++count_;
        return true;
    }
    auto size() const -> std::size_t {
        std::lock_guard<std::mutex> lock{m_};
        return count_;
    }
private:
    mutable std::mutex m_;                  // schuetzt alles darunter
    std::array<int, 16> entries_{};
    std::size_t count_{0};
};

auto report(const char* who, int value, bool ok) -> void {
    std::printf("%-7s Wert %d %s\n", who, value, ok ? "protokolliert" : "abgelehnt");
}

auto main() -> int {
    EventLog log;
    report("main:", 5, log.add(5));
    report("main:", -1, log.add(-1));

    std::thread sensor{[&log] { report("sensor:", 7, log.add(7)); }};
    sensor.join();

    std::printf("Eintraege: %u (erwartet 2)\n", static_cast<unsigned>(log.size()));
}
