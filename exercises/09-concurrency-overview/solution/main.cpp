// Uebung 09, Loesung: std::thread und std::mutex statt der OS-API.
// - Das Protokoll ist eine Klasse mit eigener Sperre; std::lock_guard
//   gibt auf jedem Weg frei.
// - Jeder Kanal zaehlt fuer sich. Geteilt wird nichts, bis der Thread
//   eingesammelt ist; danach liest main ohne Sperre.
// - Die Threads gehoeren JoiningThread-Objekten, auch der Fehlerpfad
//   sammelt sie ein.
#include <array>
#include <cstdio>
#include <mutex>
#include <thread>
#include <utility>

constexpr int samples_per_channel{1000000};
constexpr int event_every{250000};                // 4 Ereignisse je Kanal

class EventLog {
public:
    auto add(int code) -> bool {
        std::lock_guard<std::mutex> lock{m_};
        if (code < 0) return false;
        events_[static_cast<std::size_t>(count_) % events_.size()] = code;
        ++count_;
        return true;
    }
    auto size() const -> int {
        std::lock_guard<std::mutex> lock{m_};
        return count_;
    }
private:
    mutable std::mutex m_;
    std::array<int, 32> events_{};
    int count_{0};
};

class JoiningThread {
public:
    explicit JoiningThread(std::thread t) : t_{std::move(t)} {}
    ~JoiningThread() { if (t_.joinable()) t_.join(); }
    JoiningThread(JoiningThread&&) noexcept = default;
private:
    std::thread t_;
};

struct Channel {
    int id{0};
    unsigned long samples{0};                     // gehoert dem Kanal-Thread
    int events_lost{0};
};

auto sample_channel(Channel& ch, EventLog& log) -> void {
    for (int i = 0; i < samples_per_channel; ++i) {
        ++ch.samples;
        if (i % event_every == 0 && !log.add(ch.id * 100 + i / event_every))
            ++ch.events_lost;
    }
}

enum class Result { ok, channel2_not_ready };

auto run_acquisition(bool channel2_ok, EventLog& log,
                       std::array<Channel, 2>& channels) -> Result {
    channels = {Channel{1}, Channel{2}};
    JoiningThread t1{std::thread{[&] { sample_channel(channels[0], log); }}};
    if (!channel2_ok)
        return Result::channel2_not_ready;        // t1 wird eingesammelt
    JoiningThread t2{std::thread{[&] { sample_channel(channels[1], log); }}};
    return Result::ok;                            // t2, dann t1
}

auto main() -> int {
    EventLog log;
    std::printf("Selbsttest: %s (erwartet abgelehnt)\n",
                log.add(-1) ? "protokolliert" : "abgelehnt");

    std::array<Channel, 2> channels;
    Result rc = run_acquisition(true, log, channels);
    std::printf("Lauf 1: %s, Messwerte %lu (erwartet 2000000)\n",
                rc == Result::ok ? "ok" : "Fehler",
                channels[0].samples + channels[1].samples);
    std::printf("Lauf 1: Ereignisse %d protokolliert, %d verloren (erwartet 8, 0)\n",
                log.size(), channels[0].events_lost + channels[1].events_lost);

    rc = run_acquisition(false, log, channels);
    std::printf("Lauf 2: %s, Kanal 1 eingesammelt mit %lu Messwerten\n",
                rc == Result::ok ? "ok" : "Kanal 2 nicht bereit", channels[0].samples);
}
