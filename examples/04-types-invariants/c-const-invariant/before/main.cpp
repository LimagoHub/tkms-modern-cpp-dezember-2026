// before: Eine Kalibriertabelle mit Invariante (Stuetzstellen aufsteigend
// sortiert). Der Getter gibt das Innere heraus, und die Invariante haelt
// nur, solange niemand hineinschreibt.
#include <cstdio>

class Calibration {
public:
    Calibration() : n_(4) {
        const int raw[4] = {100, 200, 300, 400};
        for (int i = 0; i < n_; ++i) raw_[i] = raw[i];
    }
    int* points() { return raw_; }           // fuer Diagnose und Feinjustage
    int size() { return n_; }

    // Index der ersten Stuetzstelle >= value, binaere Suche.
    int segment(int value) {
        int lo = 0, hi = n_;
        while (lo < hi) {
            int mid = (lo + hi) / 2;
            if (raw_[mid] < value) lo = mid + 1; else hi = mid;
        }
        return lo;
    }

private:
    int raw_[8];
    int n_;
};

void print(Calibration& c) {                 // kein const: size() ist nicht const
    for (int i = 0; i < c.size(); ++i) std::printf(" %d", c.points()[i]);
    std::printf("\n");
}

int main() {
    Calibration cal;
    std::printf("  Segment fuer 250: %d\n", cal.segment(250));

    cal.points()[1] = 350;                   // "nur kurz nachjustiert"
    std::printf("  Stuetzstellen:"); print(cal);
    std::printf("  Segment fuer 250: %d\n", cal.segment(250));
}
