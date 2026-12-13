// Compiler Explorer: x86-64 gcc 13.1, -O2. Daneben 04-strong-type-after.cpp.
int configure(int channel, int gain) { return channel * 16 + gain; }

int setup() { return configure(1, 8); }
