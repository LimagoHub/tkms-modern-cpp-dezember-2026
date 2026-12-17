// before: Konstanten und Berechnungen als Makros. Der Praeprozessor ersetzt
// Text, bevor der Compiler etwas sieht: kein Typ, kein Gueltigkeitsbereich,
// keine Klammern, die man nicht selbst hinschreibt.
#include <cstdio>

#define HEADER_SIZE 4
#define PAYLOAD_SIZE 60
#define FRAME_SIZE HEADER_SIZE + PAYLOAD_SIZE
#define SQUARE(x) ((x) * (x))
#define MAX(a, b) ((a) > (b) ? (a) : (b))



static int reads = 0;
int read_sensor() { return 20 + ++reads; }

int main() {


    unsigned char ring[2 * FRAME_SIZE];
    std::printf("Ringpuffer fuer 2 Frames: %zu Bytes (erwartet 128)\n", sizeof ring);

    int i = 3;
    int sq = SQUARE(i++);           // i++ zweimal ohne Reihenfolge: undefined behavior
    std::printf("SQUARE(i++) = %d, i = %d (erwartet 9 und 4)\n", sq, i);

    int peak = MAX(read_sensor(), 15);
    std::printf("MAX(read_sensor(), 15) = %d nach %d Lesevorgaengen (erwartet 21 nach 1)\n", peak, reads);
}
