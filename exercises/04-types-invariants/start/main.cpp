// start: Ein PWM-Ausgang im klassischen Stil. Oeffentliche Felder, init(),
// alles int. Die Regeln stehen im Kommentar.
#include <cstdio>

// Regeln:
//  - channel ist 0..3
//  - period_us > 0, duty_us <= period_us
//  - vor der ersten Benutzung muss init() aufgerufen werden
struct PwmOutput {
    int channel;
    int period_us;
    int duty_us;
    bool initialized;

    PwmOutput() : channel(0), period_us(0), duty_us(0), initialized(false) {}

    bool init(int ch, int period) {
        if (ch < 0 || ch > 3 || period <= 0) return false;
        channel = ch; period_us = period; duty_us = 0; initialized = true;
        return true;
    }

    // Tastgrad in Prozent, 0..100
    void set_duty_percent(int percent) { duty_us = period_us * percent / 100; }

    int duty_percent() { return period_us > 0 ? duty_us * 100 / period_us : 0; }
};

void report(PwmOutput& p) {
    std::printf("  Kanal %d: Periode %d us, Puls %d us, Tastgrad %d %%\n",
                p.channel, p.period_us, p.duty_us, p.duty_percent());
}

int main() {
    PwmOutput fan;
    fan.init(2, 1000);
    fan.set_duty_percent(40);
    report(fan);

    PwmOutput led;
    led.init(1, 500);
    led.duty_us = 800;                // "kurz heller"
    report(led);

    PwmOutput motor;
    motor.init(20, 1);                // gemeint: Periode 20 us, Kanal 1
    motor.set_duty_percent(50);
    report(motor);

    PwmOutput heater;
    heater.init(0, 2000);
    heater.set_duty_percent(30);
    heater.period_us = 1000;          // Periode halbiert, Puls nicht angepasst
    report(heater);
}
