// Simulierte Flash-Schicht im C-Stil. Ein Schreibvorgang beginnt mit
// flash_begin und muss mit genau einem flash_commit oder flash_abort enden.
// Waehrenddessen muss die Bus-Sperre gehalten werden.
#pragma once
#include <cstdio>

namespace flash {

struct Record { int id; int value; };

inline int& locks()     { static int n = 0; return n; }
inline int& open_tx()   { static int n = 0; return n; }
inline int& committed() { static int n = 0; return n; }

inline void bus_lock()   { ++locks(); }
inline void bus_unlock() { --locks(); }

// Slot 2 ist belegt.
inline int begin(int slot) {
    if (slot == 2) return -1;
    ++open_tx();
    std::printf("  begin(slot %d)\n", slot);
    return 100 + slot;
}

// Negative Werte kann der Flash nicht speichern.
inline int write(int, const Record& r) { return r.value < 0 ? -1 : 0; }

inline void commit(int h) { --open_tx(); ++committed(); std::printf("  commit(%d)\n", h); }
inline void abort(int h)  { --open_tx(); std::printf("  abort(%d)\n", h); }

inline void report() {
    std::printf("Sperren gehalten: %d, offene Schreibvorgaenge: %d, festgeschrieben: %d\n",
                locks(), open_tx(), committed());
}

}  // namespace flash
