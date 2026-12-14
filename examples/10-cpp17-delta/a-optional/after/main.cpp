// after (C++17): std::optional<T> ist ein T oder nichts, im Typ sichtbar.
// Es liegt im Objekt selbst, ohne Heap: sizeof ist T plus ein Flag.
#include <array>
#include <cstddef>
#include <cstdio>
#include <optional>

struct Calibration {
    int offset;
    int gain;
};

const std::array<bool, 4> eeprom_valid{{true, false, true, true}};

auto read_calibration(int channel) -> std::optional<Calibration> {
    if (channel < 0 || channel >= 4) return std::nullopt;
    if (!eeprom_valid[static_cast<std::size_t>(channel)]) return std::nullopt;
    return Calibration{10 * channel, 100 + channel};
}

auto find_free_buffer(const std::array<bool, 8>& in_use) -> std::optional<std::size_t> {
    for (std::size_t i = 0; i < in_use.size(); ++i)
        if (!in_use[i]) return i;
    return std::nullopt;
}

auto main() -> int {
    for (int ch = 0; ch < 3; ++ch) {
        if (const auto cal = read_calibration(ch))      // true, wenn ein Wert da ist
            std::printf("Kanal %d: offset %d, gain %d\n", ch, cal->offset, cal->gain);
        else
            std::printf("Kanal %d: keine Kalibrierung\n", ch);
    }

    std::array<bool, 8> in_use{{true, true, true, false, true, true, true, true}};
    if (const auto buf = find_free_buffer(in_use))
        std::printf("freier Puffer: %u\n", static_cast<unsigned>(*buf));
    in_use[3] = true;
    std::printf("freier Puffer: %s\n", find_free_buffer(in_use) ? "ja" : "keiner");

    std::printf("sizeof(Calibration) = %u, sizeof(std::optional<Calibration>) = %u\n",
                static_cast<unsigned>(sizeof(Calibration)),
                static_cast<unsigned>(sizeof(std::optional<Calibration>)));
}
