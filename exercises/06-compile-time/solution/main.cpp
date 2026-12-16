// solution: Dieselbe Konfiguration mit constexpr-Konstanten, constexpr-
// Funktionen und einem enum class. Was zur Compilezeit feststeht, wird zur
// Compilezeit geprueft.
#include <cstdint>
#include <cstdio>

// constexpr-Variablen (C++11): typisiert, mit Scope, im Debugger sichtbar.
// UART_BASE + UART_CR_OFFSET war Text; uart_cr ist ein Wert.
constexpr std::uint32_t f_cpu = 48000000;
constexpr std::uint32_t uart_base = 0x40011000;
constexpr std::uint32_t uart_cr_offset = 0x0C;
constexpr std::uint32_t uart_cr = uart_base + uart_cr_offset;
constexpr std::uint32_t oversample = 2;

// constexpr-Funktionen: Die Argumente werden ausgewertet, bevor gerechnet
// wird. Damit sind die Klammerfehler aus BAUD_DIV und TIMEOUT_CYCLES weg.
//
// Beide bestehen aus genau einem return und laufen damit schon mit C++11
// (-std=c++11). In C++11 darf der Rumpf nur dieses eine return enthalten,
// Fallunterscheidungen gehen nur mit ?:, Schleifen nur als Rekursion. Erst ab
// C++14 sind lokale Variablen, if und Schleifen im Rumpf erlaubt.
constexpr auto baud_div(std::uint32_t clk, std::uint32_t baud) -> std::uint32_t { return clk / baud; }
constexpr auto timeout_cycles(std::uint32_t ms) -> std::uint32_t { return ms * (f_cpu / 1000); }

enum class Parity { none, even, odd };           // C++11

constexpr std::uint32_t div_115200 = baud_div(f_cpu, 115200 * oversample);
static_assert(div_115200 > 0 && div_115200 <= 0xFFFF, "Teiler passt nicht ins 16-Bit-Register");
static_assert(uart_cr % 4 == 0, "Register muessen wortausgerichtet sein");

// Zusatz 300 Baud: 48000000 / 600 = 80000 > 0xFFFF. Die Zeilen unten brechen
// den Build ab. In der Makro-Fassung waere der Wert beim Schreiben ins
// 16-Bit-Register still abgeschnitten worden (80000 & 0xFFFF = 14464), und
// man haette es erst an falscher Baudrate auf der Leitung gemerkt.
//
// constexpr std::uint32_t div_300 = baud_div(f_cpu, 300 * oversample);
// static_assert(div_300 > 0 && div_300 <= 0xFFFF, "Teiler passt nicht ins 16-Bit-Register");

auto configure(std::uint32_t cr_word, std::uint32_t div, std::uint32_t timeout, Parity parity) -> void {
    std::printf("  CR-Wort:    0x%08X\n", static_cast<unsigned>(cr_word));
    std::printf("  Teiler:     %u\n", static_cast<unsigned>(div));
    std::printf("  Timeout:    %u Takte\n", static_cast<unsigned>(timeout));
    std::printf("  Paritaet:   %d\n", static_cast<int>(parity));   // enum class braucht den expliziten Cast
}

auto main() -> int {
    const std::uint32_t fast = 1;
    std::printf("Konfiguration:\n");
    configure(uart_cr / 4,                       // Wortindex des Steuerregisters
              div_115200,                        // Teiler fuer 115200 Baud
              timeout_cycles(fast + 9),          // 10 ms: erst fast + 9, dann * 48000
              Parity::even);
    // configure(uart_cr / 4, div_115200, timeout_cycles(10), 3);   // Fehler: int ist keine Parity

    // Zusatz fast + 9: Eine constexpr-Funktion ist auch eine ganz normale
    // Funktion. Mit Laufzeitargumenten laeuft sie zur Laufzeit, mit
    // Konstanten darf der Compiler sie vorab rechnen. Erzwungen wird die
    // Compilezeit erst durch einen constexpr-Kontext (constexpr-Variable,
    // static_assert, Arraygroesse, Template-Argument).
}
