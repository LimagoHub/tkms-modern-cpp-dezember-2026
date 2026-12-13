// after: Erst pruefen, ob die Addition passt, dann addieren. Es entsteht nie
// ein Ueberlauf, also gibt es nichts, was der Compiler wegoptimieren darf.
//
// Lokal:            Preset mingw-debug gegen mingw-release, Ausgaben gleich.
// Compiler Explorer: x86-64 gcc 13.1, -O2, Funktion ByteCounter::add.
#include <cstdio>
#include <limits>

class ByteCounter {
public:
    explicit ByteCounter(int start) : total_{start} {}

    // Liefert false, wenn der Zaehler ueberlaufen wuerde. Vorbedingung: len >= 0.
    bool add(int len) {
        if (len < 0 || len > std::numeric_limits<int>::max() - total_) return false;
        total_ += len;
        return true;
    }
    int total() const { return total_; }

private:
    int total_;
};

int main() {
    ByteCounter c{std::numeric_limits<int>::max() - 5};
    const bool ok = c.add(10);
    std::printf("add(10) bei INT_MAX-5: %s, Zaehler %d\n", ok ? "angenommen" : "abgelehnt", c.total());
    std::printf("erwartet:              abgelehnt, Zaehler 2147483642\n");
}
