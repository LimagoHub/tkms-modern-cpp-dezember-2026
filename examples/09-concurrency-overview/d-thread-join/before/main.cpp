// before: Hund, Katze und Maus melden sich je zehnmal, jeder in seinem
// eigenen Thread. main wartet auf die Katze, laesst dann die Maus los und
// endet. Die std::thread-Objekte werden zerstoert, und zwei davon sind
// noch nicht eingesammelt: Der Destruktor ruft std::terminate.
#include <chrono>
#include <cstdio>
#include <random>
#include <string>
#include <thread>
#include <utility>

// Ein Funktionsobjekt: Der Laut steckt im Objekt, operator() ist der Ablauf.
class Animal {
public:
    explicit Animal(std::string sound) : sound_{std::move(sound)} {}
    void operator()() const {
        std::mt19937 rng{std::random_device{}()};
        std::uniform_int_distribution<int> pause_ms{0, 1000};
        for (int i = 0; i < 10; ++i) {
            std::printf("%s\n", sound_.c_str());
            std::this_thread::sleep_for(std::chrono::milliseconds{pause_ms(rng)});
        }
    }
private:
    std::string sound_;
};

int main() {
    std::thread hund{Animal{"wau"}};
    std::thread katze{Animal{"miau"}};
    katze.join();
    std::thread maus{Animal{"piep"}};



}   // hund und maus sind noch joinable: std::terminate
