// before (C++14): Ein Wert soll big-endian in einen Sendepuffer. Ganzzahlen,
// Gleitkommazahlen und Aufzaehlungen brauchen je einen anderen Weg. Ohne
// if constexpr waehlt man ihn ueber Ueberladungen und ein Tag-Argument
// (tag dispatch): drei Funktionen fuer eine Aufgabe, verbunden ueber Typen,
// die man erst lesen lernen muss.
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <type_traits>

template <typename U>
std::size_t put_unsigned(std::uint8_t* out, U value) {
    for (std::size_t i = 0; i < sizeof(U); ++i)
        out[i] = static_cast<std::uint8_t>(value >> (8 * (sizeof(U) - 1 - i)));
    return sizeof(U);
}

// Ganzzahlen
template <typename T>
std::size_t put_be_impl(std::uint8_t* out, T value, std::true_type /*integral*/,
                        std::false_type /*enum*/) {
    return put_unsigned(out, static_cast<std::make_unsigned_t<T>>(value));
}

// Aufzaehlungen: ueber den zugrunde liegenden Typ
template <typename T>
std::size_t put_be_impl(std::uint8_t* out, T value, std::false_type, std::true_type) {
    using U = std::make_unsigned_t<std::underlying_type_t<T>>;
    return put_unsigned(out, static_cast<U>(value));
}

// float: Bits mit memcpy holen (Baustein 08)
inline std::size_t put_be_impl(std::uint8_t* out, float value, std::false_type,
                               std::false_type) {
    std::uint32_t bits;
    std::memcpy(&bits, &value, sizeof bits);
    return put_unsigned(out, bits);
}

template <typename T>
std::size_t put_be(std::uint8_t* out, T value) {
    return put_be_impl(out, value, std::is_integral<T>{}, std::is_enum<T>{});
}

enum class Command : std::uint8_t { read = 0x52, write = 0x57 };

int main() {
    std::array<std::uint8_t, 16> frame{};
    std::size_t n = 0;
    n += put_be(frame.data() + n, Command::write);
    n += put_be(frame.data() + n, std::uint16_t{0x1234});
    n += put_be(frame.data() + n, std::int32_t{-2});
    n += put_be(frame.data() + n, 1.5f);

    std::printf("%u Bytes:", static_cast<unsigned>(n));
    for (std::size_t i = 0; i < n; ++i) std::printf(" %02X", frame[i]);
    std::printf("\n");
}
