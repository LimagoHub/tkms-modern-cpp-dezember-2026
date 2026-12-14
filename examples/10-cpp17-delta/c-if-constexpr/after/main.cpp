// after (C++17): if constexpr waehlt den Zweig beim Uebersetzen. Die nicht
// gewaehlten Zweige werden fuer diesen Typ nicht instanziiert, muessen also
// fuer ihn auch nicht uebersetzbar sein. Eine Funktion statt vier.
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <type_traits>

template <typename U>
auto put_unsigned(std::uint8_t* out, U value) -> std::size_t {
    for (std::size_t i = 0; i < sizeof(U); ++i)
        out[i] = static_cast<std::uint8_t>(value >> (8 * (sizeof(U) - 1 - i)));
    return sizeof(U);
}

template <typename T>
auto put_be(std::uint8_t* out, T value) -> std::size_t {
    if constexpr (std::is_enum_v<T>) {
        using U = std::make_unsigned_t<std::underlying_type_t<T>>;
        return put_unsigned(out, static_cast<U>(value));
    } else if constexpr (std::is_integral_v<T>) {
        return put_unsigned(out, static_cast<std::make_unsigned_t<T>>(value));
    } else if constexpr (std::is_same_v<T, float>) {
        std::uint32_t bits;
        std::memcpy(&bits, &value, sizeof bits);
        return put_unsigned(out, bits);
    } else {
        static_assert(sizeof(T) == 0, "put_be: Typ wird nicht unterstuetzt");
    }
}

enum class Command : std::uint8_t { read = 0x52, write = 0x57 };

auto main() -> int {
    std::array<std::uint8_t, 16> frame{};
    std::size_t n{0};
    n += put_be(frame.data() + n, Command::write);
    n += put_be(frame.data() + n, std::uint16_t{0x1234});
    n += put_be(frame.data() + n, std::int32_t{-2});
    n += put_be(frame.data() + n, 1.5f);
    // n += put_be(frame.data() + n, 1.5);   // double: static_assert schlaegt an

    std::printf("%u Bytes:", static_cast<unsigned>(n));
    for (std::size_t i = 0; i < n; ++i) std::printf(" %02X", frame[i]);
    std::printf("\n");
}
