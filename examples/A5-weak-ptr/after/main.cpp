// A5 weak_ptr, after: Der Cache beobachtet nur. Er kennt das Geraet,
// solange es jemand benutzt, und haelt es nicht am Leben.
#include <cstdio>
#include <map>
#include <memory>
#include <string>

class Device {
public:
    explicit Device(std::string path) : path_{std::move(path)} { std::printf("open  %s\n", path_.c_str()); }
    ~Device() { std::printf("close %s\n", path_.c_str()); }
    Device(const Device&) = delete;
    auto operator=(const Device&) -> Device& = delete;
    auto write(const char* msg) const -> void { std::printf("  %s <- %s\n", path_.c_str(), msg); }
private:
    std::string path_;
};

std::map<std::string, std::weak_ptr<Device>> cache;

auto open_device(const std::string& path) -> std::shared_ptr<Device> {
    auto& slot = cache[path];
    // lock() prueft und sichert in einem Schritt. "if (!slot.expired()) slot.lock()"
    // sind zwei Schritte; dazwischen kann ein anderer Thread den letzten Besitzer loslassen.
    if (auto dev = slot.lock()) return dev;
    auto dev = std::make_shared<Device>(path);
    slot = dev;
    return dev;
}

auto main() -> int {
    {
        auto a = open_device("COM3");
        auto b = open_device("COM3");   // dasselbe Geraet, kein zweites open
        a->write("init");
        b->write("start");
    }                                   // hier: close COM3
    std::printf("alle Benutzer fertig\n");
    auto c = open_device("COM3");       // wird neu geoeffnet
    c->write("wieder da");
    std::printf("Ende main\n");
}
