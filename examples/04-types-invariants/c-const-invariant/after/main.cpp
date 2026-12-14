// after: Lesen geht ueber const-Funktionen, Aendern nur ueber eine Funktion,
// die die Invariante prueft. Wer nur liest, bekommt const.
#include <cstdio>

class Calibration {
public:
    Calibration() : raw_{100, 200, 300, 400}, n_{4} {}

    auto points() const -> const int* { return raw_; }
    auto size() const -> int { return n_; }

    // Aendert eine Stuetzstelle nur, wenn die Reihenfolge erhalten bleibt.
    auto adjust(int i, int value) -> bool {
        if (i < 0 || i >= n_) return false;
        if (i > 0 && value <= raw_[i - 1]) return false;
        if (i < n_ - 1 && value >= raw_[i + 1]) return false;
        raw_[i] = value;
        return true;
    }

    auto segment(int value) const -> int {
        int lo = 0, hi = n_;
        while (lo < hi) {
            const int mid = (lo + hi) / 2;
            if (raw_[mid] < value) lo = mid + 1; else hi = mid;
        }
        return lo;
    }

private:
    int raw_[8];
    int n_;
};

auto print(const Calibration& c) -> void {
    for (int i = 0; i < c.size(); ++i) std::printf(" %d", c.points()[i]);
    std::printf("\n");
}

auto main() -> int {
    Calibration cal;
    std::printf("  Segment fuer 250: %d\n", cal.segment(250));

    // cal.points()[1] = 350;                // Fehler: const int*
    const bool ok = cal.adjust(1, 350);
    std::printf("  adjust(1, 350): %s\n", ok ? "ok" : "abgelehnt");
    std::printf("  Stuetzstellen:"); print(cal);
    std::printf("  Segment fuer 250: %d\n", cal.segment(250));
}
