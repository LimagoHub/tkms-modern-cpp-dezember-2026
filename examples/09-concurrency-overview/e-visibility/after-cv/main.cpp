// after-cv: wie after, aber ohne aktives Warten. Das Schwein hat ein Mutex
// und eine condition_variable (beides C++11). main schlaeft in
// warte_auf_gewicht(), bis die Fuetterung es weckt, statt einen Kern mit
// einer Schleife auszulasten. gewicht_ ist wieder ein einfaches int, das
// das Mutex schuetzt; atomic braucht es dafuer nicht.
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <mutex>
#include <random>
#include <string>
#include <thread>
#include <utility>

class Schwein {
public:
    explicit Schwein(std::string name) : name_{std::move(name)} {}
    ~Schwein() { if (fuetterung_.joinable()) fuetterung_.join(); }
    Schwein(const Schwein&) = delete;
    auto operator=(const Schwein&) -> Schwein& = delete;

    auto gewicht() const -> int {
        std::lock_guard<std::mutex> lock{m_};
        return gewicht_;
    }
    // Blockiert ohne CPU-Last, bis das Gewicht erreicht ist.
    auto warte_auf_gewicht(int ziel) const -> void {
        std::unique_lock<std::mutex> lock{m_};
        satt_.wait(lock, [&] { return gewicht_ >= ziel; });   // Praedikat: gegen spurious wakeups
    }
    auto fuettern() -> void {
        if (fuetterung_.joinable()) fuetterung_.join();
        fuetterung_ = std::thread{[this] { fuettern_impl(); }};
    }
    auto print() const -> void {
        std::printf("Schwein{name='%s', gewicht=%d}\n", name_.c_str(), gewicht());
    }
private:
    auto fuettern_impl() -> void {
        std::mt19937 rng{std::random_device{}()};
        std::uniform_int_distribution<int> dauer_ms{0, 5000};
        std::this_thread::sleep_for(std::chrono::milliseconds{dauer_ms(rng)});
        {
            std::lock_guard<std::mutex> lock{m_};
            ++gewicht_;
        }                                                // erst entsperren ...
        satt_.notify_all();                              // ... dann wecken
    }
    std::string name_;
    mutable std::mutex m_;
    mutable std::condition_variable satt_;
    int gewicht_{10};                                    // geschuetzt durch m_
    std::thread fuetterung_;                             // zuletzt: wird zuerst zerstoert
};

auto main() -> int {
    Schwein schwein{"Miss Piggy"};
    schwein.print();
    schwein.fuettern();
    schwein.print();
    schwein.warte_auf_gewicht(11);
    schwein.print();
}
