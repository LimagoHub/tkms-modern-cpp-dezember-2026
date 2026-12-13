// Compiler Explorer: x86-64 gcc 13.1, -O2. Daneben 04-strong-type-before.cpp.
struct Channel { explicit Channel(int v) : value{v} {} int value; };
struct Gain    { explicit Gain(int v) : value{v} {} int value; };

int configure(Channel channel, Gain gain) { return channel.value * 16 + gain.value; }

int setup() { return configure(Channel{1}, Gain{8}); }
