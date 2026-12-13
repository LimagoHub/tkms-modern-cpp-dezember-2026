// Uebung 10: Ein Telemetrie-Protokoll im C++14-Stil. Es funktioniert.
// Bring es auf C++17, ohne die Ausgabe zu aendern.
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <mutex>
#include <type_traits>
#include <utility>

namespace telemetry {
namespace proto {

static const std::uint8_t sync_byte = 0xA5;     // stuende in einem Header

enum class Kind : std::uint8_t { temperature = 1, voltage = 2, counter = 3 };

struct Header {
    Kind kind;
    std::uint8_t length;
};

// true, wenn buf mit einem gueltigen Kopf beginnt; dann steht er in out.
bool parse_header(const std::uint8_t* buf, std::size_t size, Header& out) {
    if (size < 3 || buf[0] != sync_byte) return false;
    if (buf[1] < 1 || buf[1] > 3) return false;
    out.kind = static_cast<Kind>(buf[1]);
    out.length = buf[2];
    return true;
}

// Big-endian schreiben, per tag dispatch fuer Ganzzahlen und Aufzaehlungen.
template <typename U>
std::size_t put_unsigned(std::uint8_t* out, U value) {
    for (std::size_t i = 0; i < sizeof(U); ++i)
        out[i] = static_cast<std::uint8_t>(value >> (8 * (sizeof(U) - 1 - i)));
    return sizeof(U);
}
template <typename T>
std::size_t put_be_impl(std::uint8_t* out, T value, std::true_type /*enum*/) {
    return put_unsigned(out, static_cast<std::make_unsigned_t<std::underlying_type_t<T>>>(value));
}
template <typename T>
std::size_t put_be_impl(std::uint8_t* out, T value, std::false_type /*enum*/) {
    return put_unsigned(out, static_cast<std::make_unsigned_t<T>>(value));
}
template <typename T>
std::size_t put_be(std::uint8_t* out, T value) {
    return put_be_impl(out, value, std::is_enum<T>{});
}

// Bytes pro Messwert. Temperatur und Spannung brauchen ein Statusbyte mehr.
int payload_size(Kind kind) {
    int bytes = 0;
    switch (kind) {
    case Kind::temperature:
    case Kind::voltage:
        bytes += 1;                               // Statusbyte
        /* fallthrough */
    case Kind::counter:
        bytes += 4;                               // Wert
        break;
    }
    return bytes;
}

class Statistics {
public:
    void count(Kind kind) {
        std::lock_guard<std::mutex> lock{m_};
        ++per_kind_[static_cast<std::size_t>(kind) - 1];
    }
    // Liefert die haeufigste Art und ihre Anzahl.
    std::pair<Kind, int> most_frequent() const {
        std::lock_guard<std::mutex> lock{m_};
        const auto it = std::max_element(per_kind_.begin(), per_kind_.end());
        return std::make_pair(static_cast<Kind>(it - per_kind_.begin() + 1), *it);
    }
private:
    mutable std::mutex m_;
    std::array<int, 3> per_kind_{{0, 0, 0}};
};

}  // namespace proto
}  // namespace telemetry

int main() {
    using namespace telemetry::proto;

    const std::array<std::array<std::uint8_t, 3>, 5> received{{
        {{0xA5, 1, 5}}, {{0xA5, 3, 4}}, {{0x00, 1, 5}}, {{0xA5, 3, 4}}, {{0xA5, 9, 1}}}};

    Statistics stats;
    for (std::size_t i = 0; i < received.size(); ++i) {
        Header h;
        if (parse_header(received[i].data(), received[i].size(), h)) {
            stats.count(h.kind);
            std::printf("Telegramm %u: Art %d, %d Bytes Nutzdaten\n", static_cast<unsigned>(i),
                        static_cast<int>(h.kind), payload_size(h.kind));
        } else {
            std::printf("Telegramm %u: ungueltig\n", static_cast<unsigned>(i));
        }
    }

    const std::pair<Kind, int> top = stats.most_frequent();
    std::printf("haeufigste Art: %d (%d mal)\n", static_cast<int>(top.first), top.second);

    std::array<std::uint8_t, 8> reply{};
    std::size_t n = 0;
    n += put_be(reply.data() + n, sync_byte);
    n += put_be(reply.data() + n, top.first);
    n += put_be(reply.data() + n, static_cast<std::int16_t>(-300));
    std::printf("Antwort:");
    for (std::size_t i = 0; i < n; ++i) std::printf(" %02X", reply[i]);
    std::printf("\n");
}
