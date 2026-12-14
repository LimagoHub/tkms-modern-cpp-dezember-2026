// after: Der Konstruktor stellt die Invariante her. Die Parameter sind
// Typen, deren Werte alle gueltig sind, also kann er nicht scheitern.
#include <cstdio>

enum class Baud { b9600, b115200 };          // enum class: C++11
enum class DataBits { seven, eight };

class Uart {
public:
    Uart(Baud baud, DataBits bits) : baud_{baud}, bits_{bits} {}

    auto send(const char* msg) const -> void {
        std::printf("  [%s] gesendet mit %d Baud, %d Datenbits\n", msg,
                    baud_ == Baud::b9600 ? 9600 : 115200,
                    bits_ == DataBits::seven ? 7 : 8);
    }

private:
    Baud baud_;
    DataBits bits_;
};

auto main() -> int {
    const Uart debug{Baud::b115200, DataBits::eight};
    debug.send("start");

    const Uart modem{Baud::b115200, DataBits::eight};
    // const Uart bad(DataBits::eight, Baud::b115200);   // Fehler: vertauscht
    // const Uart bad(8, 115200);                        // Fehler: kein int
    modem.send("AT");

    // Uart sensor;                                      // Fehler: kein Standardkonstruktor
}
