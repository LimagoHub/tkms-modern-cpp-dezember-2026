#include <iostream>


#include <array>
#include <chrono>
#include <cstdio>
#include <mutex>
#include <thread>

class Bank {
public:
    void print_balances() const {
        std::lock_guard<std::mutex> lock{m_};
       print_balances_locked();
    }
    void transfer(std::size_t from, std::size_t to, int amount, int work_ms) {
        std::lock_guard<std::mutex> lock{m_};
        int slip = accounts_[from];      // Zettel: Kontostand abgeschrieben
        slip -= amount;
        std::this_thread::sleep_for(std::chrono::milliseconds{work_ms});
        accounts_[from] = slip;          // ueberschreibt, was inzwischen kam
        accounts_[to] += amount;
        print_balances_locked();
    }
    int sum() const { return accounts_[0] + accounts_[1] + accounts_[2]; }
private:

    auto print_balances_locked() const -> void {
        for (std::size_t i = 0; i < accounts_.size(); ++i)
            std::printf("Konto Nr. %u: Saldo %d Euro\n", static_cast<unsigned>(i + 1), accounts_[i]);
        std::printf("--------------------------\n");
    }

    std::array<int, 3> accounts_{{30, 50, 100}};
    mutable std::mutex m_;               // schuetzt accounts_
};

// Ein Angestellter fuehrt genau eine Ueberweisung aus.
// operator() entspricht run() in Java und wird im neuen Thread aufgerufen.
class Angestellter {
public:
    Angestellter(Bank& bank, std::size_t from, std::size_t to, int amount, int work_ms)
        : bank_{bank}, from_{from}, to_{to}, amount_{amount}, work_ms_{work_ms} {}

    void operator()() const { bank_.transfer(from_, to_, amount_, work_ms_); }

private:
    Bank& bank_;        // alle Angestellten arbeiten auf derselben Bank
    std::size_t from_;
    std::size_t to_;
    int amount_;
    int work_ms_;
};

int main() {
    Bank bank;
    std::printf("Kontostand vorher:\n");
    bank.print_balances();

    // Jede Ueberweisung in einem eigenen Thread.
    std::thread a1{Angestellter{bank, 0, 1, 20, 300}};
    std::thread a2{Angestellter{bank, 1, 2, 20, 200}};
    std::thread a3{Angestellter{bank, 2, 0, 20, 100}};
    a1.join();
    a2.join();
    a3.join();

    std::printf("Summe: %d Euro (erwartet 180)\n", bank.sum());
}
