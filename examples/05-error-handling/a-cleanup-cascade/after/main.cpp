// after: Dieselbe Funktion mit RAII. Jeder Fehlerpfad ist ein return, und
// freigegeben wird in den Destruktoren, in umgekehrter Reihenfolge.
// Kommt ohne Exceptions aus (baut auch mit -fno-exceptions).
#include "raii.hpp"

enum class ReadError { none, no_device, no_buffer, read_failed, bad_checksum };

struct ReadResult {
    ReadError error;
    int sum;
};

auto read_block(int addr) -> ReadResult {
    BusLock lock;
    Device dev{addr};
    if (!dev.valid()) return {ReadError::no_device, 0};

    PoolBuffer buf = take_buffer();
    if (!buf) return {ReadError::no_buffer, 0};

    if (hw::dev_read(dev.fd(), buf.get()) < 0) return {ReadError::read_failed, 0};

    if (buf->data[63] == 0) return {ReadError::bad_checksum, 0};

    int sum = 0;
    for (unsigned char c : buf->data) sum += c;
    return {ReadError::none, sum};
}

auto main() -> int {
    const int addrs[] = {1, 3, 5, 7};
    for (int addr : addrs) {
        const ReadResult r = read_block(addr);
        std::printf("Adresse %d: fehler=%d sum=%d\n", addr, static_cast<int>(r.error), r.sum);
    }
    hw::report();
}
