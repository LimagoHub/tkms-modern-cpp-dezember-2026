// Compiler Explorer: x86-64 gcc 13.1, -O2. Daneben 02-array-after.cpp.
#include <stdint.h>

int32_t sum(const int16_t* s, int n) {
    int32_t total = 0;
    for (int i = 0; i < n; ++i) total += s[i];
    return total;
}

int32_t sum_block() {
    int16_t block[16];
    for (int i = 0; i < 16; ++i) block[i] = static_cast<int16_t>(i);
    return sum(block, 16);
}
