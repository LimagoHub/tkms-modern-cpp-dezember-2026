// before: Ein Bytezaehler prueft auf Ueberlauf, wie man es seit C kennt:
// erst addieren, dann vergleichen. Signed overflow ist undefined behavior,
// der Compiler darf annehmen, dass er nicht passiert, und streicht die Pruefung.
//
// Lokal:            Preset mingw-debug gegen mingw-release, Ausgaben vergleichen.
// Compiler Explorer: x86-64 gcc 13.1, -O0 gegen -O2, Funktion ByteCounter::add.
#include <climits>
#include <cstdio>

class ByteCounter {
public:
    explicit ByteCounter(int start) : total_(start) {}

    // Liefert false, wenn der Zaehler ueberlaufen wuerde.
    bool add(int len) {
        const int next = total_ + len;
        if (next < total_) return false;   // "Ueberlauf erkannt"
        total_ = next;
        return true;
    }
    int total() const { return total_; }

private:
    int total_;
};

int main() {
    ByteCounter c(INT_MAX - 5);
    const bool ok = c.add(10);
    std::printf("add(10) bei INT_MAX-5: %s, Zaehler %d\n", ok ? "angenommen" : "abgelehnt", c.total());
    std::printf("erwartet:              abgelehnt, Zaehler 2147483642\n");
}
