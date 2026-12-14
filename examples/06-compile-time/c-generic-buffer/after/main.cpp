// after: Derselbe Ringpuffer als Klassentemplate. Elementtyp und Kapazitaet
// sind Teil des Typs, der Speicher liegt im Objekt, kein Heap.
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <optional>

template <typename T, std::size_t N>
class RingBuffer {
    static_assert(N > 0, "Kapazitaet muss groesser 0 sein");   // C++11
public:
    auto push(const T& v) -> bool {
        if (count_ == N) return false;
        data_[(head_ + count_) % N] = v;
        ++count_;
        return true;
    }
    auto pop() -> std::optional<T> {                                  // C++17
        if (count_ == 0) return std::nullopt;
        T v = data_[head_];
        head_ = (head_ + 1) % N;
        --count_;
        return v;
    }
    auto size() const -> std::size_t { return count_; }

private:
    std::array<T, N> data_{};
    std::size_t head_ = 0;
    std::size_t count_ = 0;
};

struct Sample { std::int32_t timestamp; std::int16_t value; };

auto main() -> int {
    RingBuffer<std::int16_t, 8> raw;
    RingBuffer<Sample, 8> samples;

    const Sample s = {1000, 42};
    // raw.push(s);                 // Fehler: Sample ist kein int16_t
    samples.push(s);
    raw.push(7);

    if (const auto out = samples.pop())
        std::printf("timestamp=%d value=%d (erwartet 1000 und 42)\n",
                    static_cast<int>(out->timestamp), static_cast<int>(out->value));
    std::printf("sizeof(RingBuffer<int16_t, 8>) = %zu Bytes\n", sizeof raw);
}
