// Uebung 02: Kanalkonfiguration mit Out-Parametern (Referenzen, C++98-Stil). Zwei Ergebnisse sind falsch.
#include <cstdio>

struct Range { int lo; int hi; };
struct Channel { int id; int gain; int offset; Range range; };

// Skaliert einen Messbereich um factor.
void scale_range(const Range& in, int factor, Range& out) {
    out.lo = in.lo * factor;
    out.hi = out.lo + (in.hi - in.lo) * factor;
}

// Legt die Konfiguration fuer einen Kanal an. Ein Verstaerker (gain > 1)
// braucht eine Nullpunktkorrektur, ohne Verstaerker ist offset 0.
void make_channel(int id, int gain, Channel& out) {
    out.id = id;
    out.gain = gain;
    if (gain != 1) out.offset = 100 / gain;
    out.range.lo = -1000;
    out.range.hi = 1000;
}

void print(const Channel& c) {
    std::printf("Kanal %d: gain=%d offset=%d bereich=[%d, %d]\n",
                c.id, c.gain, c.offset, c.range.lo, c.range.hi);
}

int main() {
    Channel c;
    make_channel(1, 4, c);
    scale_range(c.range, c.gain, c.range);
    print(c);

    make_channel(2, 1, c);   // Kanal 2 ohne Verstaerker
    scale_range(c.range, c.gain, c.range);
    print(c);
}
