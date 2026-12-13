// A6 function/bind, before: Funktionen mit std::bind zusammengesteckt (C++11),
// dazu remove_if, dessen Ergebnis verworfen wird.
#include <algorithm>
#include <cstdio>
#include <functional>
#include <vector>

double scale(double raw, double factor) { return raw * factor; }
double shift(double value, double offset) { return value + offset; }
bool above(int value, int limit) { return value > limit; }

int main() {
    using namespace std::placeholders;

    // ADC-Zaehlwert -> Millivolt. Was ist _1, was wird zuerst angewendet?
    std::function<double(double)> to_millivolt =
        std::bind(shift, std::bind(scale, _1, 0.805664), -12.5);
    std::printf("2048 counts = %.2f mV\n", to_millivolt(2048));

    std::vector<int> samples{3, 15, 7, 22, 9, 31};
    std::remove_if(samples.begin(), samples.end(), std::bind(above, _1, 10));
    std::printf("Ausreisser entfernt? %zu Werte:", samples.size());
    for (int s : samples) std::printf(" %d", s);
    std::printf("\n");
}
