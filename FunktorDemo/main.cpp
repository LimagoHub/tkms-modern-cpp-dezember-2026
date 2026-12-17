#include <algorithm>
#include <iostream>
#include <random>
#include <vector>

// Statusbehafteter Funktor: merkt sich die Summe in einer Member-Variablen
class Summierer {
public:
    void operator()(int wert) { summe_ += wert; }
    int summe() const {
        return summe_;
    }

private:
    int summe_ { 0 };
};

int main() {
    // 10 zufällige zweistellige Zahlen (10..99)
    std::mt19937 gen{std::random_device{}()};
    std::uniform_int_distribution<int> dist{10, 99};

    std::vector<int> zahlen(10);
    std::generate(zahlen.begin(), zahlen.end(), [&] { return dist(gen); });

    for (int z : zahlen) std::cout << z << ' ';
    std::cout << '\n';

    // for_each gibt den Funktor (mit Zustand) per Wert zurück!
    // Wichtig: Rückgabewert verwenden, sonst geht die Summe in der Kopie verloren.
    Summierer ergebnis = std::for_each(zahlen.begin(), zahlen.end(), Summierer{});

    std::cout << "Summe: " << ergebnis.summe() << '\n';
    return 0;
}
