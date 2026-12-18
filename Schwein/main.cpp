#include <atomic>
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

    int gewicht() const { return gewicht_; }
    void fuettern() {
        if (fuetterung_.joinable()) fuetterung_.join();  // vorige Fuetterung abwarten
        fuetterung_ = std::thread{[this] { futtern_impl(); }};
    }
    void print() const {
        std::printf("Schwein{name='%s', gewicht=%d}\n", name_.c_str(), gewicht_.load());
    }

    // Blockiert ohne CPU-Last, bis das Gewicht erreicht ist.
    auto warte_auf_gewicht(int ziel) const -> void {
        std::unique_lock<std::mutex> lock{m_};
        satt_.wait(lock, [&] { return gewicht_ >= ziel; });   // Praedikat: gegen spurious wakeups
    }
private:
    void futtern_impl() {
        std::this_thread::sleep_for(std::chrono::seconds{2});
        {
            std::lock_guard<std::mutex> lock{m_};
            ++gewicht_;
        }
        satt_.notify_all();
    }

    std::string name_;
    std::atomic<int> gewicht_{10};
    std::thread fuetterung_;
    mutable std::mutex m_;
    mutable std::condition_variable satt_;
};

int main() {



    Schwein schwein{"Miss Piggy"};
    schwein.print();
    schwein.fuettern();
    schwein.print();
     schwein.warte_auf_gewicht(11);   // aktives Warten
    schwein.print();
}