// Compiler Explorer: x86-64 gcc 13.1, -O2. Daneben 01-unique-ptr-after.cpp.
// Lokal: g++ -std=c++17 -O2 -S -masm=intel -o - 01-unique-ptr-before.cpp
#include <cstdio>

int first_char(const char* path) {
    std::FILE* f = std::fopen(path, "r");
    if (!f) return -1;
    const int c = std::fgetc(f);
    std::fclose(f);
    return c;
}
