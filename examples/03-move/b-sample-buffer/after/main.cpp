// after: Derselbe Messpuffer, Rule of Five richtig: Move ist noexcept, die
// Zuweisung geht ueber copy-and-swap und gibt den alten Speicher frei.
#include <cstddef>
#include <cstdio>
#include <type_traits>
#include <utility>
#include <vector>

static int g_live = 0;
static int g_copies = 0;

class SampleBuffer {
public:
    explicit SampleBuffer(std::size_t cap = 4) : data_{new int[cap]}, cap_{cap}, size_{0} { ++g_live; }
    ~SampleBuffer() { if (data_) { delete[] data_; --g_live; } }

    SampleBuffer(const SampleBuffer& o) : data_{new int[o.cap_]}, cap_{o.cap_}, size_{o.size_} {
        ++g_live; ++g_copies;
        for (std::size_t i = 0; i < size_; ++i) data_[i] = o.data_[i];
    }
    SampleBuffer(SampleBuffer&& o) noexcept
        : data_{std::exchange(o.data_, nullptr)},         // std::exchange: C++14
          cap_{std::exchange(o.cap_, 0)},
          size_{std::exchange(o.size_, 0)} {}

    // Eine Zuweisung fuer beide Faelle: Der Parameter wird kopiert oder
    // verschoben, dann getauscht. Der alte Inhalt stirbt mit dem Parameter.
    auto operator=(SampleBuffer other) noexcept -> SampleBuffer& { swap(other); return *this; }

    auto swap(SampleBuffer& o) noexcept -> void {
        std::swap(data_, o.data_);
        std::swap(cap_, o.cap_);
        std::swap(size_, o.size_);
    }
    auto push(int v) -> void { if (size_ < cap_) data_[size_++] = v; }

private:
    int* data_;
    std::size_t cap_;
    std::size_t size_;
};

static_assert(std::is_nothrow_move_constructible<SampleBuffer>::value,
              "vector verschiebt nur, wenn Move noexcept ist");

auto main() -> int {
    {
        SampleBuffer a, b;
        a.push(1);
        b = std::move(a);
    }
    std::printf("nach Move-Zuweisung: %d Bloecke offen\n", g_live);

    std::vector<SampleBuffer> v;
    for (int i = 0; i < 5; ++i) v.emplace_back();
    std::printf("vector mit 5 Puffern: %d Kopien beim Wachsen\n", g_copies);
}
