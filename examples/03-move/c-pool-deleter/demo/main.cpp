// demo: Ein Deleter mit Zustand bei Move, Move-Zuweisung und Umwandlung in
// shared_ptr. Erst die Ausgabe vorhersagen, dann laufen lassen.
#include "pool.hpp"

auto main() -> int {
    BufferPool x{"X"}, y{"Y"};
    PoolBuffer a = acquire(x);
    PoolBuffer b = acquire(y);

    std::puts("1: b = std::move(a)");
    b = std::move(a);

    std::puts("2: a.reset()");
    a.reset();

    std::puts("3: shared_ptr");
    {
        std::shared_ptr<Buffer> s = std::move(b);
        std::shared_ptr<Buffer> t = s;
        std::printf("  use_count = %ld, b leer: %d\n", s.use_count(), b == nullptr);
    }

    std::puts("4: a.reset(y.take())");
    a.reset(y.take());

    std::puts("5: Ende main");
}
