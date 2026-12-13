// A7 unordered_map, before: Schluessel als tuple<int,int>, Hash durch
// Multiplikation der Einzel-Hashes. Was ist get<0>, was get<1>?
#include <cstdio>
#include <functional>
#include <string>
#include <tuple>
#include <unordered_map>

using Key = std::tuple<int, int>;   // (bus, adresse)

struct KeyHash {
    std::size_t operator()(const Key& k) const {
        return std::hash<int>{}(std::get<0>(k)) * std::hash<int>{}(std::get<1>(k));
    }
};

int main() {
    std::unordered_map<Key, std::string, KeyHash> devices;
    for (int addr = 0x08; addr < 0x78; ++addr) {   // 7-Bit-I2C-Adressen auf Bus 0 und 1
        devices[Key{0, addr}] = "sensor";
        devices[Key{1, addr}] = "aktor";
    }
    const Key probe{0, 0x48};
    std::printf("%zu Eintraege, %zu Buckets\n", devices.size(), devices.bucket_count());
    std::printf("Bucket von (0, 0x48) enthaelt %zu Eintraege\n",
                devices.bucket_size(devices.bucket(probe)));

    for (const auto& entry : devices)
        if (std::get<1>(entry.first) == 0x48)
            std::printf("bus %d: %s\n", std::get<0>(entry.first), entry.second.c_str());
}
