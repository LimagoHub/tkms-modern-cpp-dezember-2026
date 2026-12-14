// A7 unordered_map, after: Der Schluessel ist ein eigener Typ mit Namen
// statt Positionen, und der Hash nutzt, was man ueber den Schluessel weiss.
#include <cstdint>
#include <cstdio>
#include <functional>
#include <string>
#include <unordered_map>

struct BusAddress {
    std::uint8_t bus;
    std::uint8_t address;   // 7 Bit
    friend auto operator==(BusAddress a, BusAddress b) -> bool { return a.bus == b.bus && a.address == b.address; }
};

// Zwei Bytes passen verlustfrei in einen size_t: ein perfekter Hash.
// Allgemeiner Fall: Einzel-Hashes mischen (hash_combine-Muster), nie multiplizieren.
struct BusAddressHash {
    auto operator()(BusAddress k) const noexcept -> std::size_t {
        return std::hash<unsigned>{}((unsigned{k.bus} << 8) | k.address);
    }
};

auto main() -> int {
    std::unordered_map<BusAddress, std::string, BusAddressHash> devices;
    for (std::uint8_t addr = 0x08; addr < 0x78; ++addr) {
        devices[{0, addr}] = "sensor";
        devices[{1, addr}] = "aktor";
    }
    const BusAddress probe{0, 0x48};
    std::printf("%zu Eintraege, %zu Buckets\n", devices.size(), devices.bucket_count());
    std::printf("Bucket von (0, 0x48) enthaelt %zu Eintraege\n",
                devices.bucket_size(devices.bucket(probe)));

    for (const auto& [key, role] : devices)   // structured bindings: C++17
        if (key.address == 0x48)
            std::printf("bus %d: %s\n", key.bus, role.c_str());
}
