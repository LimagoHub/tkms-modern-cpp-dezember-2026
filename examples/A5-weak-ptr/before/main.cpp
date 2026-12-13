// A5 weak_ptr, before: Ein Cache haelt shared_ptr auf offene Geraete.
// Der Cache ist damit Miteigentuemer: Kein Geraet wird je wieder geschlossen.
#include <cstdio>
#include <map>
#include <memory>
#include <string>

class Device {
public:
    explicit Device(std::string path) : path_(std::move(path)) { std::printf("open  %s\n", path_.c_str()); }
    ~Device() { std::printf("close %s\n", path_.c_str()); }
    Device(const Device&) = delete;
    Device& operator=(const Device&) = delete;
    void write(const char* msg) const { std::printf("  %s <- %s\n", path_.c_str(), msg); }
private:
    std::string path_;
};

std::map<std::string, std::shared_ptr<Device>> cache;

std::shared_ptr<Device> open_device(const std::string& path) {
    auto& slot = cache[path];
    if (!slot) slot = std::make_shared<Device>(path);
    return slot;
}

int main() {
    {
        auto a = open_device("COM3");
        auto b = open_device("COM3");   // dasselbe Geraet, kein zweites open
        a->write("init");
        b->write("start");
    }
    std::printf("alle Benutzer fertig, COM3 sollte zu sein\n");
    auto c = open_device("COM3");       // noch offen: der Cache haelt es fest
    c->write("noch da");
    std::printf("Ende main\n");
}
