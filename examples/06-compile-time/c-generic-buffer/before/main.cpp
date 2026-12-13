// before: C++98-Stil. Ein Ringpuffer fuer beliebige Elemente als Klasse, aber
// ohne Template ("Templates blaehen den Code auf"): void* und Elementgroesse.
// Der Compiler weiss nicht, was drinsteht.
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <stdint.h>

class Ring {
public:
    Ring(void* storage, std::size_t elem_size, std::size_t cap)
        : data_(static_cast<unsigned char*>(storage)), elem_size_(elem_size),
          cap_(cap), head_(0), count_(0) {}

    bool push(const void* elem) {
        if (count_ == cap_) return false;
        std::size_t pos = (head_ + count_) % cap_;
        std::memcpy(data_ + pos * elem_size_, elem, elem_size_);
        ++count_;
        return true;
    }
    bool pop(void* out) {
        if (count_ == 0) return false;
        std::memcpy(out, data_ + head_ * elem_size_, elem_size_);
        head_ = (head_ + 1) % cap_;
        --count_;
        return true;
    }

private:
    unsigned char* data_;
    std::size_t elem_size_, cap_, head_, count_;
};

struct Sample { int32_t timestamp; int16_t value; };

int main() {
    int16_t storage[8];
    Ring raw(storage, sizeof(int16_t), 8);   // fuer Rohwerte angelegt

    Sample s = {1000, 42};
    raw.push(&s);                            // aber ein Sample hineingelegt

    Sample out = {0, 0};
    raw.pop(&out);                           // und als Sample gelesen
    std::printf("timestamp=%d value=%d (erwartet 1000 und 42)\n",
                static_cast<int>(out.timestamp), static_cast<int>(out.value));
}
