// start: Geraete-Handle im C++98-Stil. Nicht kopierbar, deshalb wandert es
// als Zeiger durchs Programm, und der Besitz steht nur in Kommentaren.
#include "device.hpp"
#include <vector>

class DeviceHandle {
public:
    explicit DeviceHandle(const char* name) : fd_(dev::open(name)) {}
    ~DeviceHandle() { dev::close(fd_); }
    int fd() const { return fd_; }

private:
    DeviceHandle(const DeviceHandle&);             // nicht implementiert
    DeviceHandle& operator=(const DeviceHandle&);  // nicht implementiert
    int fd_;
};

// Liefert 0, wenn das Geraet nicht antwortet. Der Aufrufer muss delete aufrufen.
DeviceHandle* open_checked(const char* name) {
    DeviceHandle* h = new DeviceHandle(name);
    if (!dev::ping(h->fd(), name)) {
        std::printf("  %s antwortet nicht\n", name);
        return 0;
    }
    return h;
}

// Der Bus uebernimmt die Geraete, die ihm uebergeben werden, und gibt sie frei.
class Bus {
public:
    Bus() {}
    ~Bus() {
        for (std::size_t i = 0; i < devices_.size(); ++i) delete devices_[i];
    }
    void attach(DeviceHandle* h) { devices_.push_back(h); }  // uebernimmt Besitz
    std::size_t size() const { return devices_.size(); }

private:
    Bus(const Bus&);
    Bus& operator=(const Bus&);
    std::vector<DeviceHandle*> devices_;
};

int main() {
    {
        Bus bus;
        const char* names[] = {"adc0", "xdac0", "adc1"};
        for (int i = 0; i < 3; ++i) {
            DeviceHandle* h = open_checked(names[i]);
            if (h) bus.attach(h);
        }
        std::printf("am Bus: %zu Geraete\n", bus.size());

        // Ein Ersatzgeraet, das spaeter gegen ein anderes getauscht wird.
        DeviceHandle* spare = open_checked("adc2");
        delete spare;
        spare = open_checked("adc3");
        delete spare;
    }
    dev::report();
}
