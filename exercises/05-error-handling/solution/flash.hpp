// Simulierte Flash-Schicht im C-Stil. Ein Schreibvorgang beginnt mit
// flash_begin und muss mit genau einem flash_commit oder flash_abort enden.
// Waehrenddessen muss die Bus-Sperre gehalten werden.
#pragma once
#include <cstdio>

namespace flash {

struct Record { int id; int value; };

inline auto locks() -> int&     { static int n = 0; return n; }
inline auto open_tx() -> int&   { static int n = 0; return n; }
inline auto committed() -> int& { static int n = 0; return n; }

inline auto bus_lock() -> void   { ++locks(); }
inline auto bus_unlock() -> void { --locks(); }

// Slot 2 ist belegt.
inline auto begin(int slot) -> int {
    if (slot == 2) return -1;
    ++open_tx();
    std::printf("  begin(slot %d)\n", slot);
    return 100 + slot;
}

// Negative Werte kann der Flash nicht speichern.
inline auto write(int, const Record& r) -> int { return r.value < 0 ? -1 : 0; }

inline auto commit(int h) -> void { --open_tx(); ++committed(); std::printf("  commit(%d)\n", h); }
inline auto abort(int h) -> void  { --open_tx(); std::printf("  abort(%d)\n", h); }

inline auto report() -> void {
    std::printf("Sperren gehalten: %d, offene Schreibvorgaenge: %d, festgeschrieben: %d\n",
                locks(), open_tx(), committed());
}

}  // namespace flash
