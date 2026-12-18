// after: Wer einen Thread startet, besitzt ihn und sammelt ihn ein. Das
// steht hier ausdruecklich da; Beispiel c zeigt, wie ein Objekt das
// uebernimmt (JoiningThread, ab C++20 std::jthread).
#include <chrono>
#include <cstdio>
#include <random>
#include <string>
#include <thread>
#include <utility>

class Animal {
public:
    explicit Animal(std::string sound) : sound_{std::move(sound)} {}
    auto operator()() const -> void {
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

void f(int x) {};

auto main() -> int {
    std::thread t{f, 10};
    std::thread hund{Animal{"wau"}};
    std::thread katze{Animal{"miau"}};
    katze.join();
    std::thread maus{Animal{"piep"}};
    hund.join();
    maus.join();
    std::printf("alle Tiere fertig\n");
}
