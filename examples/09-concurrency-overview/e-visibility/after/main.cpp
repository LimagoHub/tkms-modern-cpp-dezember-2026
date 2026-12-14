// after: gewicht_ ist ein std::atomic<int> (C++11). volatile waere die
// falsche Antwort: Es ist fuer Hardware-Register gedacht und synchronisiert
// nichts. Ausserdem gehoert der Fuetterungs-Thread dem Schwein und wird im
// Destruktor eingesammelt, statt per detach verloren zu gehen.
#include <atomic>
#include <chrono>
#include <cstdio>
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

    auto gewicht() const -> int { return gewicht_.load(); }
    auto fuettern() -> void {
        if (fuetterung_.joinable()) fuetterung_.join();  // vorige Fuetterung abwarten
        fuetterung_ = std::thread{[this] { fuettern_impl(); }};
    }
    auto print() const -> void {
        std::printf("Schwein{name='%s', gewicht=%d}\n", name_.c_str(), gewicht_.load());
    }
private:
    auto fuettern_impl() -> void {
        std::mt19937 rng{std::random_device{}()};
        std::uniform_int_distribution<int> dauer_ms{0, 5000};
        std::this_thread::sleep_for(std::chrono::milliseconds{dauer_ms(rng)});
        ++gewicht_;                                      // atomar: Lesen und Schreiben in einem
    }
    std::string name_;
    std::atomic<int> gewicht_{10};
    std::thread fuetterung_;                             // zuletzt: wird zuerst zerstoert
};

auto main() -> int {
    Schwein schwein{"Miss Piggy"};
    schwein.print();
    schwein.fuettern();
    schwein.print();
    while (schwein.gewicht() < 11) {}    // aktives Warten; ohne: siehe after-cv
    schwein.print();
}
