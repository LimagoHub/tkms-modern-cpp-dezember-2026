// A6 function/bind, after: Lambdas statt bind, erase-remove statt verworfenem
// remove_if, und std::function nur dort, wo der Typ wirklich verschwinden muss.
#include <algorithm>
#include <cstdio>
#include <functional>
#include <vector>

// Template-Parameter: kein Typ-Erasure, kann inline werden, alloziert nie.
template <typename Pred>
auto drop_if(std::vector<int>& v, Pred pred) -> void {
    v.erase(std::remove_if(v.begin(), v.end(), pred), v.end());   // C++20: std::erase_if
}

auto main() -> int {
    const double factor = 0.805664;
    const double offset = -12.5;
    auto to_millivolt = [factor, offset](double counts) { return counts * factor + offset; };
    std::printf("2048 counts = %.2f mV\n", to_millivolt(2048));

    std::vector<int> samples{3, 15, 7, 22, 9, 31};
    const int limit = 10;
    drop_if(samples, [limit](int s) { return s > limit; });
    std::printf("Ausreisser entfernt: %zu Werte:", samples.size());
    for (int s : samples) std::printf(" %d", s);
    std::printf("\n");

    // std::function speichert jeden passenden Aufrufbaren, mit Typ-Erasure.
    // Ab einer implementierungsabhaengigen Groesse legt es ihn auf den Heap.
    struct Big { double coeff[8]; } big{};
    std::function<double(double)> stored = [big](double x) { return x * big.coeff[0]; };
    std::printf("sizeof Lambda: %zu, sizeof std::function: %zu\n",
                sizeof(to_millivolt), sizeof(stored));
}
