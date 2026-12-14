// after: Ein Mutex als Member der Bank und ein std::lock_guard (C++11) in
// transfer. Die Sperre gehoert zu den Daten, die sie schuetzt, und wird auf
// jedem Weg freigegeben. Die Ueberweisungen laufen nacheinander.
#include <array>
#include <chrono>
#include <cstdio>
#include <mutex>
#include <thread>

class Bank {
public:
    auto print_balances() const -> void {
        std::lock_guard<std::mutex> lock{m_};
        print_balances_locked();
    }
    auto transfer(std::size_t from, std::size_t to, int amount, int work_ms) -> void {
        std::lock_guard<std::mutex> lock{m_};
        int slip = accounts_[from];
        slip -= amount;
        std::this_thread::sleep_for(std::chrono::milliseconds{work_ms});
        accounts_[from] = slip;
        accounts_[to] += amount;
        print_balances_locked();         // m_ ist nicht rekursiv: nicht print_balances()
    }
    auto sum() const -> int {
        std::lock_guard<std::mutex> lock{m_};
        return accounts_[0] + accounts_[1] + accounts_[2];
    }
private:
    auto print_balances_locked() const -> void {
        for (std::size_t i = 0; i < accounts_.size(); ++i)
            std::printf("Konto Nr. %u: Saldo %d Euro\n", static_cast<unsigned>(i + 1), accounts_[i]);
        std::printf("--------------------------\n");
    }
    mutable std::mutex m_;               // schuetzt accounts_
    std::array<int, 3> accounts_{{30, 50, 100}};
};

auto main() -> int {
    Bank bank;
    std::printf("Kontostand vorher:\n");
    bank.print_balances();

    std::thread a1{[&bank] { bank.transfer(0, 1, 20, 300); }};
    std::thread a2{[&bank] { bank.transfer(1, 2, 20, 200); }};
    std::thread a3{[&bank] { bank.transfer(2, 0, 20, 100); }};
    a1.join();
    a2.join();
    a3.join();

    std::printf("Summe: %d Euro (erwartet 180)\n", bank.sum());
}
