#pragma once
#include <array>
#include <cstddef>
#include <cstdio>
#include <functional>
#include <memory>

struct Buffer { std::array<unsigned char, 256> data; };

// Fester Pool ohne Heap: N Puffer in einem Array.
class BufferPool {
public:
    explicit BufferPool(const char* name) : name_{name} {}
    BufferPool(const BufferPool&) = delete;
    auto operator=(const BufferPool&) -> BufferPool& = delete;

    auto take() -> Buffer* {
        for (std::size_t i = 0; i < N; ++i)
            if (!used_[i]) { used_[i] = true; return &slots_[i]; }
        return nullptr;
    }
    auto give_back(Buffer* b) -> void {
        std::less<const Buffer*> lt;   // totale Ordnung auch fuer fremde Zeiger
        if (lt(b, slots_.data()) || !lt(b, slots_.data() + N)) {
            std::printf("  %s: FEHLER, fremder Puffer\n", name_);
            return;
        }
        std::size_t i = static_cast<std::size_t>(b - slots_.data());
        used_[i] = false;
        std::printf("  %s: Puffer %zu zurueck\n", name_, i);
    }
    auto in_use() const -> int {
        int n = 0;
        for (bool u : used_) n += u;
        return n;
    }
private:
    static constexpr std::size_t N = 4;
    const char* name_;
    std::array<Buffer, N> slots_{};
    std::array<bool, N> used_{};
};

struct PoolDeleter {
    BufferPool* pool = nullptr;
    auto operator()(Buffer* b) const -> void { pool->give_back(b); }
};
using PoolBuffer = std::unique_ptr<Buffer, PoolDeleter>;

inline auto acquire(BufferPool& pool) -> PoolBuffer {
    return PoolBuffer{pool.take(), PoolDeleter{&pool}};
}
