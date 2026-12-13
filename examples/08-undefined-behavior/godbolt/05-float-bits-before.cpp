// Compiler Explorer: x86-64 gcc 13.1, -O2. Daneben 05-float-bits-after.cpp.
// Undefined behavior (strict aliasing), erzeugt aber oft denselben Code.
#include <stdint.h>

uint32_t float_bits(float v) { return *reinterpret_cast<uint32_t*>(&v); }
