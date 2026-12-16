// solution: RAII fuer Sperre und Schreibvorgang. Ein Schreibvorgang, der
// nicht ausdruecklich festgeschrieben wurde, wird im Destruktor abgebrochen.
// Ohne Exceptions, Fehler als enum class.
#include "flash.hpp"
#include <utility>

class BusLock {
public:
    BusLock() { flash::bus_lock(); }
    ~BusLock() { flash::bus_unlock(); }
    BusLock(const BusLock&) = delete;
    auto operator=(const BusLock&) -> BusLock& = delete;
};

class FlashTransaction {
public:
    explicit FlashTransaction(int slot) : h_{flash::begin(slot)} {}
    ~FlashTransaction() { if (h_ >= 0) flash::abort(h_); }
    FlashTransaction(const FlashTransaction&) = delete;
    auto operator=(const FlashTransaction&) -> FlashTransaction& = delete;

    auto valid() const -> bool { return h_ >= 0; }
    auto write(const flash::Record& r) -> bool { return flash::write(h_, r) >= 0; }
    auto commit() -> void { flash::commit(std::exchange(h_, -1)); }   // danach bricht der Destruktor nichts mehr ab

private:
    int h_;
};

enum class SaveError { none, slot_busy, invalid_record };

auto save_records(int slot, const flash::Record* r, int n) -> SaveError {
    BusLock lock;                       // zuerst angelegt, zuletzt freigegeben
    FlashTransaction tx{slot};
    if (!tx.valid()) return SaveError::slot_busy;

    for (int i = 0; i < n; ++i)
        if (!tx.write(r[i])) return SaveError::invalid_record;

    tx.commit();
    return SaveError::none;
}

auto main() -> int {
    const flash::Record good[] = {{1, 10}, {2, 20}, {3, 30}};
    const flash::Record bad[]  = {{1, 10}, {2, -5}, {3, 30}};

    std::printf("Slot 1: fehler=%d\n", static_cast<int>(save_records(1, good, 3)));
    std::printf("Slot 2: fehler=%d\n", static_cast<int>(save_records(2, good, 3)));
    std::printf("Slot 3: fehler=%d\n", static_cast<int>(save_records(3, bad, 3)));
    flash::report();
}
