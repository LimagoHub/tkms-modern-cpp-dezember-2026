// before: Drei Ueberweisungen laufen gleichzeitig, ohne Sperre. Jede liest
// den Kontostand, braucht eine Weile und schreibt dann zurueck. Was ein
// anderer Thread in der Zwischenzeit geschrieben hat, wird ueberschrieben.
//
// Die Pausen sind fest, damit der Verlust bei jedem Lauf auftritt:
// 0->1 braucht 300 ms, 1->2 200 ms, 2->0 100 ms.
#include <array>
#include <chrono>
#include <cstdio>
#include <thread>

class Bank {
public:
    void print_balances() const {
        for (std::size_t i = 0; i < accounts_.size(); ++i)
            std::printf("Konto Nr. %u: Saldo %d Euro\n", static_cast<unsigned>(i + 1), accounts_[i]);
        std::printf("--------------------------\n");
    }
    void transfer(std::size_t from, std::size_t to, int amount, int work_ms) {
        int slip = accounts_[from];      // Zettel: Kontostand abgeschrieben
        slip -= amount;
        std::this_thread::sleep_for(std::chrono::milliseconds{work_ms});
        accounts_[from] = slip;          // ueberschreibt, was inzwischen kam
        accounts_[to] += amount;
        print_balances();
    }
    int sum() const { return accounts_[0] + accounts_[1] + accounts_[2]; }
private:
    std::array<int, 3> accounts_{{30, 50, 100}};
};

int main() {
    Bank bank;
    std::printf("Kontostand vorher:\n");
    bank.print_balances();

    // Jede Ueberweisung in einem eigenen Thread.
    std::thread a1{[&bank] { bank.transfer(0, 1, 20, 300); }};
    std::thread a2{[&bank] { bank.transfer(1, 2, 20, 200); }};
    std::thread a3{[&bank] { bank.transfer(2, 0, 20, 100); }};
    a1.join();
    a2.join();
    a3.join();

    std::printf("Summe: %d Euro (erwartet 180)\n", bank.sum());
}
