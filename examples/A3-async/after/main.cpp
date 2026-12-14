// A3 async, after: Das Ergebnis kommt ueber ein future zurueck, Fehler auch.
// Wer get() aufruft, wartet; einen Zustand "zu frueh gelesen" gibt es nicht.
#include <chrono>
#include <cstdio>
#include <future>
#include <numeric>
#include <stdexcept>
#include <thread>
#include <vector>

using namespace std::chrono_literals;

auto checksum(const std::vector<unsigned char>& block) -> unsigned {
    if (block.empty()) throw std::invalid_argument("leerer Block");
    return std::accumulate(block.begin(), block.end(), 0u);
}

auto main() -> int {
    const std::vector<unsigned char> block(4096, 0x5A);
    const std::vector<unsigned char> empty;

    // Ohne std::launch::async darf die Implementierung "deferred" waehlen:
    // Dann laeuft gar nichts parallel, sondern erst beim get().
    auto f1 = std::async(std::launch::async, checksum, std::cref(block));
    auto f2 = std::async(std::launch::async, checksum, std::cref(empty));

    std::printf("Pruefsumme: %u\n", f1.get());
    try {
        f2.get();   // die Exception aus dem Thread kommt hier an
    } catch (const std::exception& e) {
        std::printf("Fehler aus dem Thread: %s\n", e.what());
    }

    // Falle: future verworfen. Der Destruktor des temporaeren future wartet,
    // die beiden Aufrufe laufen nacheinander. Der Compiler warnt hier
    // (nodiscard); der Cast unterdrueckt nur die Warnung, nicht das Warten.
    const auto start = std::chrono::steady_clock::now();
    (void)std::async(std::launch::async, [] { std::this_thread::sleep_for(200ms); });
    (void)std::async(std::launch::async, [] { std::this_thread::sleep_for(200ms); });
    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - start);
    std::printf("zwei 'parallele' Aufrufe: %lld ms\n", static_cast<long long>(ms.count()));
}
