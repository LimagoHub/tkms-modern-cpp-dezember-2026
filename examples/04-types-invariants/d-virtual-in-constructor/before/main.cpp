// before: Die Basisklasse will im Konstruktor wissen, welches Registerfenster
// das Geraet belegt, und es testen. Beides ist geraetespezifisch, also virtuell.
// Im Konstruktor der Basis ist der Aufruf aber nicht polymorph: Waehrend
// Device::Device() laeuft, ist das Objekt ein Device. Der Uart-Teil existiert
// noch nicht, seine Member sind noch nicht initialisiert. Die klassische
// Antwort darauf ist init(), und damit ein Objekt mit zwei Zustaenden.
#include <cstdio>

class Device {
public:
    Device() : base_(0), ready_(false) {
        // Der naheliegende Versuch. Es laeuft Device::region(), nicht Uart::region().
        // Waere region() pure virtual, waere das undefined behavior.
        std::printf("  im Konstruktor von Device: region() = 0x%08X\n", region());
    }
    virtual ~Device() {}

    // Muss nach dem Konstruktor aufgerufen werden. false: Selbsttest gescheitert.
    bool init() {
        base_ = region();
        ready_ = self_test();
        return ready_;
    }

    void write(const char* msg) const {
        if (!ready_) { std::printf("  [0x%08X] '%s' verworfen, nicht initialisiert\n", base_, msg); return; }
        std::printf("  [0x%08X] '%s' gesendet\n", base_, msg);
    }

protected:
    virtual unsigned region() const { return 0; }
    virtual bool self_test() { return false; }

private:
    unsigned base_;
    bool ready_;
};

class Uart : public Device {
public:
    explicit Uart(unsigned base) : base_addr_(base) {}

protected:
    unsigned region() const { return base_addr_; }
    bool self_test() { return base_addr_ != 0x40004400u; }   // simuliert: an usart2 antwortet nichts

private:
    unsigned base_addr_;
};

int main() {
    Uart debug(0x40011000u);
    debug.init();
    debug.write("start");

    Uart modem(0x40004400u);
    modem.init();                   // Selbsttest scheitert, Rueckgabe ignoriert
    modem.write("AT");

    Uart sensor(0x40004800u);       // init vergessen
    sensor.write("ping");
}
