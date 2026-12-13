// start: Konfiguration eines UART-Bausteins ueber Makros, wie in vielen
// Hersteller-Headern. Berechnet werden Registeradresse, Teiler und Timeout.
#include <stdint.h>
#include <cstdio>

#define F_CPU 48000000
#define UART_BASE 0x40011000
#define UART_CR_OFFSET 0x0C
#define UART_CR UART_BASE + UART_CR_OFFSET

#define BAUD_DIV(clk, baud) clk / baud
#define OVERSAMPLE 2

// Timeout in Taktzyklen: Millisekunden * Takte pro Millisekunde
#define TIMEOUT_CYCLES(ms) ms * (F_CPU / 1000)

#define PARITY_NONE 0
#define PARITY_EVEN 1
#define PARITY_ODD  2

void configure(uint32_t cr_word, uint32_t div, uint32_t timeout, int parity) {
    std::printf("  CR-Wort:    0x%08X\n", static_cast<unsigned>(cr_word));
    std::printf("  Teiler:     %u\n", static_cast<unsigned>(div));
    std::printf("  Timeout:    %u Takte\n", static_cast<unsigned>(timeout));
    std::printf("  Paritaet:   %d\n", parity);
}

int main() {
    const int fast = 1;
    std::printf("Konfiguration:\n");
    configure(UART_CR / 4,                           // Wortindex des Steuerregisters
              BAUD_DIV(F_CPU, 115200 * OVERSAMPLE),  // Teiler fuer 115200 Baud
              TIMEOUT_CYCLES(fast + 9),              // 10 ms
              3);                                    // "gerade" Paritaet?
}
