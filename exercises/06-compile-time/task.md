# Übung 06: Ein Konfigurations-Header ohne Makros

**Ausgangslage.** `start/main.cpp` konfiguriert einen UART-Baustein über
Makros, so wie es viele Hersteller-Header tun: Basisadresse und Offset des
Steuerregisters, ein Teiler für die Baudrate, ein Timeout in Taktzyklen und
drei Konstanten für die Parität. `configure` gibt die berechneten Werte aus:

```text
Konfiguration:
  CR-Wort:    0x40011003
  Teiler:     832
  Timeout:    432001 Takte
  Paritaet:   3
```

**Aufgabe, in vier Schritten:**

1. Rechne die vier Werte von Hand aus, wie sie gemeint sind. Finde für jede
   Abweichung das Makro und die Textersetzung, die sie verursacht.
2. Ersetze alle Konstanten-Makros durch `constexpr`-Variablen (C++11) mit
   passendem Typ, und `BAUD_DIV` und `TIMEOUT_CYCLES` durch
   `constexpr`-Funktionen.
3. Ersetze die Paritäts-Makros durch ein `enum class` (C++11). `configure`
   nimmt dann keinen `int` mehr.
4. Prüfe mit `static_assert` (C++11): Der Teiler für 115200 Baud passt in
   ein 16-Bit-Register und ist größer als 0. Das Steuerregister liegt auf
   einer durch 4 teilbaren Adresse.

Richtig ist:

```text
Konfiguration:
  CR-Wort:    0x10004403
  Teiler:     208
  Timeout:    480000 Takte
  Paritaet:   1
```

**Zusatz für Schnelle:**

- Berechne zusätzlich den Teiler für 300 Baud und prüf ihn mit demselben
  `static_assert`. Was sagt der Compiler, und wann hätte man das in der
  Makro-Fassung gemerkt?
- Läuft deine Lösung auch mit `-std=c++11`? Wenn nicht: was müsstest du an
  den `constexpr`-Funktionen ändern?
- Warum ist `timeout_cycles(fast + 9)` jetzt richtig, obwohl `fast` erst
  zur Laufzeit feststeht?

## Bauen

`start/` in CLion öffnen (*File → Open*, das Verzeichnis `start` wählen) und mit
dem Preset `mingw-debug` bauen. Erst rechnen, dann bauen (Schritt 1).
