// solution: Der Konstruktor stellt die Invariante her, die Felder sind
// privat, Kanal und Zeit haben eigene Typen. Der Tastgrad wird gespeichert,
// die Pulsdauer berechnet: Dann kann sie nicht laenger als die Periode sein.
#include <cassert>
#include <chrono>
#include <cstdio>

using std::chrono::microseconds;

enum class PwmChannel { ch0, ch1, ch2, ch3 };   // C++11

class PwmOutput {
public:
    // Vorbedingung: period > 0, geprueft mit assert (nur im Debug-Build).
    // Zum Nachdenken: Was kann ein Konstruktor ohne Exceptions tun, wenn
    // die Vorbedingung verletzt ist?
    PwmOutput(PwmChannel channel, microseconds period)
        : channel_{channel}, period_{period}, percent_{0} {
        assert(period > microseconds::zero());
    }

    // 0..100, sonst abgelehnt und unveraendert.
    auto set_duty_percent(int percent) -> bool {
        if (percent < 0 || percent > 100) return false;
        percent_ = percent;
        return true;
    }

    // Der Tastgrad bleibt, die Pulsdauer folgt der Periode.
    auto set_period(microseconds period) -> bool {
        if (period <= microseconds::zero()) return false;
        period_ = period;
        return true;
    }

    auto channel() const -> PwmChannel { return channel_; }
    auto period() const -> microseconds { return period_; }
    auto pulse() const -> microseconds { return period_ * percent_ / 100; }
    auto duty_percent() const -> int { return percent_; }

private:
    PwmChannel channel_;
    microseconds period_;
    int percent_;
};

auto report(const PwmOutput& p) -> void {
    std::printf("  Kanal %d: Periode %lld us, Puls %lld us, Tastgrad %d %%\n",
                static_cast<int>(p.channel()),
                static_cast<long long>(p.period().count()),
                static_cast<long long>(p.pulse().count()),
                p.duty_percent());
}

auto main() -> int {
    using namespace std::chrono_literals;   // C++14

    PwmOutput fan{PwmChannel::ch2, 1000us};
    fan.set_duty_percent(40);
    report(fan);

    PwmOutput led{PwmChannel::ch1, 500us};
    if (!led.set_duty_percent(160)) std::printf("  led: 160 %% abgelehnt\n");
    report(led);

    PwmOutput motor{PwmChannel::ch1, 20us};
    // PwmOutput motor(20us, PwmChannel::ch1);   // Fehler: vertauscht
    motor.set_duty_percent(50);
    report(motor);

    PwmOutput heater{PwmChannel::ch0, 2ms};       // ms -> us, verlustfrei
    heater.set_duty_percent(30);
    heater.set_period(1000us);
    report(heater);
}
