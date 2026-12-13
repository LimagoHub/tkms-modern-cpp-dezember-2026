// before: C++98-Stil. Die Tabelle ist eine Klasse und prueft jede Aenderung.
// Aber sie aendert Eintrag fuer Eintrag: Scheitert einer mittendrin, ist die
// Tabelle halb alt, halb neu.
#include <cstdio>
#include <vector>

struct Update {
    Update(int c, int g) : channel(c), gain(g) {}
    int channel;
    int gain;
};

class GainTable {
public:
    GainTable() { for (int i = 0; i < 4; ++i) gain_[i] = 1; }

    // Liefert false, wenn ein Eintrag ungueltig ist (Kanal 0..3, gain 1..16).
    bool apply(const std::vector<Update>& updates) {
        for (std::size_t i = 0; i < updates.size(); ++i) {
            const Update& u = updates[i];
            if (u.channel < 0 || u.channel > 3) return false;
            if (u.gain < 1 || u.gain > 16) return false;
            gain_[u.channel] = u.gain;
        }
        return true;
    }

    void print() const {
        std::printf("  Verstaerkungen: %d %d %d %d\n", gain_[0], gain_[1], gain_[2], gain_[3]);
    }

private:
    int gain_[4];
};

int main() {
    GainTable table;
    std::vector<Update> batch;
    batch.push_back(Update(0, 4));
    batch.push_back(Update(1, 8));
    batch.push_back(Update(2, 32));   // 32 ist ungueltig
    batch.push_back(Update(3, 2));
    const bool ok = table.apply(batch);
    std::printf("apply: %s\n", ok ? "ok" : "abgelehnt");
    table.print();
}
