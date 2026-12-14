// A4 condition_variable, after: Der Konsument schlaeft, bis etwas da ist.
// Warteschlange, Sperre und Bedingung sind ein Objekt mit einer Invariante.
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <deque>
#include <mutex>
#include <optional>
#include <thread>

using Clock = std::chrono::steady_clock;

class FrameQueue {
public:
    auto push(Clock::time_point t) -> void {
        { std::lock_guard<std::mutex> lock{m_}; q_.push_back(t); }
        cv_.notify_one();   // nach dem Entsperren: der Geweckte findet die Sperre frei
    }
    auto close() -> void {
        { std::lock_guard<std::mutex> lock{m_}; closed_ = true; }
        cv_.notify_all();
    }
    // Leer heisst: geschlossen und abgearbeitet. std::optional ab C++17.
    auto pop() -> std::optional<Clock::time_point> {
        std::unique_lock<std::mutex> lock{m_};
        cv_.wait(lock, [this] { return !q_.empty() || closed_; });   // Praedikat: gegen spurious wakeups
        if (q_.empty()) return std::nullopt;
        const auto t = q_.front();
        q_.pop_front();
        return t;
    }
private:
    std::mutex m_;
    std::condition_variable cv_;
    std::deque<Clock::time_point> q_;
    bool closed_ = false;
};

auto main() -> int {
    FrameQueue queue;
    std::thread consumer{[&queue] {
        while (const auto t = queue.pop()) {
            const auto us = std::chrono::duration_cast<std::chrono::microseconds>(Clock::now() - *t);
            std::printf("Frame nach %lld us verarbeitet\n", static_cast<long long>(us.count()));
        }
    }};
    for (int i = 0; i < 5; ++i) {
        std::this_thread::sleep_for(std::chrono::milliseconds{30});
        queue.push(Clock::now());
    }
    queue.close();
    consumer.join();
}
