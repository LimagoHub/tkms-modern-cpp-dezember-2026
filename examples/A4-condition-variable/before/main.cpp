// A4 condition_variable, before: Der Konsument fragt alle 50 ms nach.
// Kostet Latenz, wenn er zu selten fragt, und CPU, wenn er zu oft fragt.
#include <chrono>
#include <cstdio>
#include <deque>
#include <mutex>
#include <thread>

using Clock = std::chrono::steady_clock;

std::mutex m;
std::deque<Clock::time_point> frames;   // Zeitstempel des Eingangs
bool done = false;

void consumer() {
    for (;;) {
        {
            std::lock_guard<std::mutex> lock(m);
            while (!frames.empty()) {
                const auto waited = Clock::now() - frames.front();
                frames.pop_front();
                std::printf("Frame nach %lld us verarbeitet\n", static_cast<long long>(
                    std::chrono::duration_cast<std::chrono::microseconds>(waited).count()));
            }
            if (done) return;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(50));   // Polling
    }
}

int main() {
    std::thread c(consumer);
    for (int i = 0; i < 5; ++i) {
        std::this_thread::sleep_for(std::chrono::milliseconds(30));
        std::lock_guard<std::mutex> lock(m);
        frames.push_back(Clock::now());
    }
    { std::lock_guard<std::mutex> lock(m); done = true; }
    c.join();
}
