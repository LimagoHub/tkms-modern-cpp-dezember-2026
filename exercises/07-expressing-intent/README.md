# 07-expressing-intent

## Worum es geht

Das Ereignisprotokoll eines Geräts liegt in einem Ringspeicher: einige
gültige Einträge, dahinter Reste. Vier Funktionen werten es mit
Indexschleifen über Zeiger und Anzahl aus, und eine davon liest an der
falschen Stelle. Die Übung ersetzt Schleifen und Zeiger durch Sprachmittel,
die sagen, was gemeint ist.

## Die Denkumstellung

Nicht *wie laufe ich über die Einträge*, sondern *was will ich wissen*:
zählen, summieren, Reihenfolge prüfen, den letzten Treffer finden. Der
gültige Teil des Speichers ist eine Sicht mit eigener Länge, kein Zeiger
mit einer Zahl daneben.

## Beispiele

| Verzeichnis | Inhalt |
|---|---|
| [`start/`](start/main.cpp) | C-Array, Zeiger plus Anzahl, vier Indexschleifen, ein falsches Ergebnis; `span.hpp` liegt bei |
| [`solution/`](solution/main.cpp) | `std::array`, `Span<const Event>`, `count_if`, `accumulate`, `is_sorted`, `find_if` rückwärts |

## Übung

Aufgabenstellung: [`task.md`](task.md).

## Stolpersteine

Siehe [`examples/07-expressing-intent/README.md`](../../examples/07-expressing-intent/README.md#stolpersteine).

## Diskussionspunkte

- Welche der vier Funktionen ist mit Algorithmus besser lesbar, welche
  nicht? Ist `last_error` mit `reverse_iterator` ein Gewinn?
- Was müsstest du ändern, wenn die Einträge in eurem Projekt nicht in einem
  Array, sondern in einem eigenen Ringpuffer liegen?
