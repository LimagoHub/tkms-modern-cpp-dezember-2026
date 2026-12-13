// before: C++98-Stil. Ein Messblock als Klasse, ohne Heap, jede Auswertung
// eine Methode mit Indexschleife. Algorithmen gab es auch in C++98, aber ohne
// Lambdas haette jede Bedingung einen eigenen Funktor gebraucht.
#include <cstdio>
#include <stdint.h>

const int16_t DROPOUT = -32768;   // Sensor hat keinen Wert geliefert
const int16_t SATURATED = 4095;   // ADC am Anschlag

class SampleBlock {
public:
    SampleBlock(const int16_t* src, int n) : n_(n) {
        for (int i = 0; i < n; ++i) s_[i] = src[i];
    }
    int size() const { return n_; }

    void remove_dropouts() {
        for (int i = 0; i < n_; ++i) {
            if (s_[i] == DROPOUT) {
                for (int j = i; j < n_ - 1; ++j)
                    s_[j] = s_[j + 1];
                --n_;
            }
        }
    }
    int count_above(int16_t limit) const {
        int c = 0;
        for (int i = 0; i < n_; ++i)
            if (s_[i] > limit) ++c;
        return c;
    }
    int16_t minimum() const {
        int16_t m = s_[0];
        for (int i = 1; i < n_; ++i)
            if (s_[i] < m) m = s_[i];
        return m;
    }
    int first_saturated() const {
        for (int i = 0; i < n_; ++i)
            if (s_[i] == SATURATED) return i;
        return -1;
    }

private:
    int16_t s_[16];
    int n_;
};

int main() {
    const int16_t raw[10] = {120, DROPOUT, DROPOUT, 340, 4095, 200, DROPOUT, 3900, 4095, 90};
    SampleBlock block(raw, 10);
    block.remove_dropouts();

    std::printf("gueltige Werte:   %d (erwartet 7)\n", block.size());
    std::printf("ueber 3000:       %d (erwartet 3)\n", block.count_above(3000));
    std::printf("Minimum:          %d (erwartet 90)\n", block.minimum());
    std::printf("erste Saettigung: Index %d (erwartet 2)\n", block.first_saturated());
}
