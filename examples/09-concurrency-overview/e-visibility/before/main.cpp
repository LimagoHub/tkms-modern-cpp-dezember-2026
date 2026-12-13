// before: Ein Schwein wird gefuettert. Das Fuettern laeuft in einem
// Hintergrund-Thread und dauert bis zu fuenf Sekunden; danach wiegt das
// Schwein ein Kilo mehr. main wartet aktiv darauf. gewicht_ ist ein
// einfaches int, das beide Threads ohne Synchronisation benutzen: ein data
// race, also undefined behavior.
//
// Mit GCC 13.3 (Linux) geprueft:
//   -O0 (mingw-debug):   laeuft durch, am Ende gewicht=11.
//   -O1:                 haengt in der Warteschleife.
//   -O2 (mingw-release): die Warteschleife ist weg, am Ende gewicht=10.
// Ohne Synchronisation darf der Compiler annehmen, dass kein anderer
// Thread gewicht_ aendert. Dann ist die Schleife entweder endlos (-O1), oder
// sie ist eine Endlosschleife ohne Wirkung, und die darf er ganz streichen
// (-O2, Fortschrittsgarantie im Standard).
#include <chrono>
#include <cstdio>
#include <random>
#include <string>
#include <thread>
#include <utility>

class Schwein {
public:
    explicit Schwein(std::string name) : name_{std::move(name)} {}
    int gewicht() const { return gewicht_; }
    void fuettern() {
        std::thread{[this] { fuettern_impl(); }}.detach();   // starten und vergessen
    }
    void print() const {
        std::printf("Schwein{name='%s', gewicht=%d}\n", name_.c_str(), gewicht_);
    }
private:
    void fuettern_impl() {
        std::mt19937 rng{std::random_device{}()};
        std::uniform_int_distribution<int> dauer_ms{0, 5000};
        std::this_thread::sleep_for(std::chrono::milliseconds{dauer_ms(rng)});
        gewicht_ = gewicht_ + 1;
    }
    std::string name_;
    int gewicht_{10};                    // von zwei Threads benutzt, ungeschuetzt
};

int main() {
    Schwein schwein{"Miss Piggy"};
    schwein.print();
    schwein.fuettern();
    schwein.print();
    while (schwein.gewicht() < 11) {}    // aktives Warten
    schwein.print();
}
