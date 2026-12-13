// before: Zweiphasige Initialisierung. Der Konstruktor legt ein Objekt an,
// das noch nicht benutzbar ist; erst init() macht es gueltig.
#include <cstdio>

class Uart {
public:
    Uart() : baud_(0), data_bits_(0), ready_(false) {}

    // Liefert false bei ungueltigen Werten. Reihenfolge: baud, data_bits.
    bool init(int baud, int data_bits) {
        if (baud != 9600 && baud != 115200) return false;
        if (data_bits < 7 || data_bits > 8) return false;
        baud_ = baud; data_bits_ = data_bits; ready_ = true;
        return true;
    }

    void send(const char* msg) {
        if (!ready_) { std::printf("  [%s] verworfen, Port nicht initialisiert\n", msg); return; }
        std::printf("  [%s] gesendet mit %d Baud, %d Datenbits\n", msg, baud_, data_bits_);
    }

private:
    int baud_;
    int data_bits_;
    bool ready_;
};

int main() {
    Uart debug;
    debug.init(115200, 8);
    debug.send("start");

    Uart modem;
    modem.init(8, 115200);          // Argumente vertauscht, Rueckgabe ignoriert
    modem.send("AT");

    Uart sensor;                    // init vergessen
    sensor.send("ping");
}
