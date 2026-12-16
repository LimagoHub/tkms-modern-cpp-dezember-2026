# 06-compile-time

## Worum es geht

Ein UART wird über Makros konfiguriert. Drei der vier berechneten Werte
sind falsch, weil der Präprozessor Text ersetzt und Klammern fehlen. Der
vierte ist eine Zahl, die keine Parität bezeichnet. Die Übung ersetzt die
Makros durch Sprachmittel, die der Compiler prüfen kann.

## Die Denkumstellung

Was zur Übersetzungszeit feststeht, ist `constexpr`, und was sich dann
prüfen lässt, prüft ein `static_assert`. Auswahlwerte sind ein `enum class`,
keine Zahlen.

## Beispiele

| Verzeichnis | Inhalt |
|---|---|
| [`start/`](start/main.cpp) | Konfiguration über Makros, drei falsche Werte, eine ungültige Parität |
| [`solution/`](solution/main.cpp) | `constexpr`, `constexpr`-Funktionen, `enum class`, `static_assert` |

## Übung

Aufgabenstellung: [`task.md`](task.md).

## Stolpersteine

Siehe [`examples/06-compile-time/README.md`](../../examples/06-compile-time/README.md#stolpersteine).

## Diskussionspunkte

- Welcher Hersteller-Header in eurem Projekt sieht so aus? Was davon dürft
  ihr ändern, und was kapselt ihr besser in eine eigene Schicht?
- Was kostet die Lösung zur Laufzeit gegenüber den Makros?
