// Uebung 02, Loesung: Ergebnisse sind Werte. Jedes Objekt wird vollstaendig
// in der Funktion angelegt, die es liefert, und ist beim Aufrufer const.
#include <cstdio>

struct Range { int lo; int hi; };
struct Channel { int id; int gain; int offset; Range range; };

// Dieselbe Formel wie vorher. Weil out lokal ist, kann es nicht mit in
// zusammenfallen.
Range scale_range(const Range& in, int factor) {
    Range out{};
    out.lo = in.lo * factor;
    out.hi = out.lo + (in.hi - in.lo) * factor;
    return out;
}

// Jedes Feld wird hier belegt. Fehlt eines, warnt GCC mit -Wextra
// (-Wmissing-field-initializers).
Channel make_channel(int id, int gain) {
    return Channel{id, gain, gain != 1 ? 100 / gain : 0, Range{-1000, 1000}};
}

// Nimmt den Kanal als Wert, aendert die Kopie und gibt sie zurueck.
Channel with_scaled_range(Channel c) {
    c.range = scale_range(c.range, c.gain);
    return c;
}

void print(const Channel& c) {
    std::printf("Kanal %d: gain=%d offset=%d bereich=[%d, %d]\n",
                c.id, c.gain, c.offset, c.range.lo, c.range.hi);
}

int main() {
    const Channel c1 = with_scaled_range(make_channel(1, 4));
    print(c1);

    const Channel c2 = with_scaled_range(make_channel(2, 1));
    print(c2);
}
