// Compiler Explorer: x86-64 gcc 13.1, -O2. Daneben 01-unique-ptr-before.cpp.
// Lokal: g++ -std=c++17 -O2 -S -masm=intel -o - 01-unique-ptr-after.cpp
#include <cstdio>
#include <memory>

struct FileCloser {
    void operator()(std::FILE* f) const { std::fclose(f); }
};
using FilePtr = std::unique_ptr<std::FILE, FileCloser>;

int first_char(const char* path) {
    FilePtr f{std::fopen(path, "r")};
    if (!f) return -1;
    return std::fgetc(f.get());
}
