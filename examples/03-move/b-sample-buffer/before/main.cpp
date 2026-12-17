// before: Ein Messpuffer mit eigener Speicherverwaltung, Rule of Five im
// klassischen Stil. Drei Fehler, die nicht sofort auffallen.
// Vorlage: Stapel aus dem C++14-Kurs 2021.
#include <cstddef>
#include <cstdio>
#include <vector>

static int g_live = 0;   // aktuell belegte Speicherbloecke
static int g_copies = 0;

class SampleBuffer {
public:
    explicit SampleBuffer(std::size_t cap = 4) : data_(new int[cap]), cap_(cap), size_(0) { ++g_live; }
    ~SampleBuffer() { if (data_) { delete[] data_; --g_live; } }

    SampleBuffer(const SampleBuffer& o) { init_from(o); ++g_copies; }
    SampleBuffer(SampleBuffer&& o) {                    // nicht noexcept
        data_ = o.data_; cap_ = o.cap_; size_ = o.size_;
        o.data_ = nullptr; o.cap_ = 0; o.size_ = 0;
    }
    SampleBuffer& operator=(const SampleBuffer& o) {
        delete[] data_; --g_live;                       // bei a = a: weg, dann kopieren
        init_from(o);
        return *this;
    }
    SampleBuffer& operator=(SampleBuffer&& o)  {
        data_ = o.data_; cap_ = o.cap_; size_ = o.size_; // alter data_ geht verloren
        o.data_ = nullptr; o.cap_ = 0; o.size_ = 0;
        return *this;
    }
    void push(int v) { if (size_ < cap_) data_[size_++] = v; }

private:
    void init_from(const SampleBuffer& o) {
        data_ = new int[o.cap_]; ++g_live;
        cap_ = o.cap_; size_ = o.size_;
        for (std::size_t i = 0; i < size_; ++i) data_[i] = o.data_[i];
    }
    int* data_;
    std::size_t cap_;
    std::size_t size_;
};

int main() {
    {
        SampleBuffer a, b;
        a.push(1);
        b = std::move(a);                               // Fehler 1
    }
    std::printf("nach Move-Zuweisung: %d Bloecke offen\n", g_live);

    std::vector<SampleBuffer> v;
    for (int i = 0; i < 5; ++i) v.emplace_back();
    std::printf("vector mit 5 Puffern: %d Kopien beim Wachsen\n", g_copies);  // Fehler 2
}
