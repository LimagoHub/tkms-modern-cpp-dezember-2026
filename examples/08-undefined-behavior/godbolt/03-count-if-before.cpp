// Compiler Explorer: x86-64 gcc 13.1, -O2. Daneben 03-count-if-after.cpp.
#include <stdint.h>

int count_above(const int16_t* s, int n, int16_t limit) {
    int c = 0;
    for (int i = 0; i < n; ++i)
        if (s[i] > limit) ++c;
    return c;
}
