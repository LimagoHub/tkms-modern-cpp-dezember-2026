#include <iostream>
#include <string>



int y = 0;

const int &getY() {
    return y;
}

void ausgabe(int &a) {
    std::cout << "Lvalue " << a << std::endl;
}

void ausgabe(int &&a) {
    std::cout << "Rvalue " << a << std::endl;
}

int sinnDesLebens() {
    return 42;
}

int main() {

    std::string s = "Hello World";
    std::string s2 = std::move(s);

    std::cout << s << std::endl;
    std::cout << s2 << std::endl;

    return 0;
}
