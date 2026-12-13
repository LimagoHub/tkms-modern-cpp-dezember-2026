# 10-cpp17-delta

## Worum es geht

Wer die Bausteine 01 bis 09 hinter sich hat, kennt den größten Teil von
C++17 schon: `std::optional` (05, 06), `std::string_view` und
`std::from_chars` (07), `std::scoped_lock` (09), garantierte copy elision
(01, 02), Fold Expressions (Anhang A8). Sie kamen dort vor, wo sie gebraucht
wurden. Dieser Baustein sammelt den Rest und ordnet ihn ein.

Der Rest ist klein. Er besteht aus Sprachmitteln, die nichts Neues
ermöglichen, aber Konventionen in den Typ oder in die Sprache holen:

- **`std::optional<T>`**: „vielleicht ein Wert“ im Typ statt `bool` plus
  Ausgabeparameter oder Sonderwert `-1`.
- **Structured bindings und `if` mit Initialisierung**: Namen für die Teile
  eines Ergebnisses, und Hilfsvariablen, die nur so lange leben, wie sie
  gebraucht werden.
- **`if constexpr`**: Fallunterscheidung nach Typ in einer Funktion statt
  über Überladungen und Tag-Typen.
- **Kleinigkeiten**: Ableitung von Template-Argumenten bei Klassen (CTAD),
  `[[nodiscard]]`, `[[fallthrough]]`, `[[maybe_unused]]`, `inline`-Variablen,
  verschachtelte Namespaces.

Die `before`-Fassungen in diesem Baustein sind C++14, nicht C++98. Es geht
um das Delta.

## Die Denkumstellung

C++17 ist kein neues Denken, sondern dasselbe Denken mit weniger
Schreibarbeit. Die Frage bleibt die aus 04: *Was steht im Typ, und was nur
im Kommentar?* Jedes Sprachmittel hier verschiebt eine Sache aus dem
Kommentar in den Code:

| Vorher im Kommentar | Jetzt im Code |
|---|---|
| „true, wenn out gültig ist“ | `std::optional<T>` |
| „-1, wenn keiner frei ist“ | `std::optional<std::size_t>` |
| „Rückgabewert prüfen!“ | `[[nodiscard]]` |
| `/* fallthrough */` | `[[fallthrough]];` |
| „it wird nur im if gebraucht“ | `if (auto it = ...; it != end)` |
| „first ist das Minimum“ | `auto [lo, hi] = ...` |

## Beispiele

Jedes Beispiel ist ein eigenständiges Teilprojekt. `before` und `after`
geben dasselbe aus, außer in d (siehe dort).

### a-optional: Vielleicht ein Wert

Pfad: [`a-optional/before`](a-optional/before/main.cpp), [`a-optional/after`](a-optional/after/main.cpp)

Eine Kalibrierung aus dem EEPROM, die es geben kann oder nicht, und die
Suche nach einem freien Puffer. `before` meldet „nicht vorhanden“ über
`bool` und Ausgabeparameter bzw. über `-1`. `after` gibt
`std::optional<Calibration>` und `std::optional<std::size_t>` zurück:

```text
sizeof(Calibration) = 8, sizeof(std::optional<Calibration>) = 12
```

`std::optional` liegt im Objekt selbst, ohne Heap: der Wert plus ein Flag,
aufgerundet auf die Ausrichtung. Es ist damit auch dort brauchbar, wo es
keine dynamische Allokation gibt.

Zugriff: `if (opt)` prüft, `*opt` und `opt->` greifen zu, ohne zu prüfen.
`opt.value()` prüft und wirft `std::bad_optional_access`. Ohne Exceptions
also `*opt` nach `if (opt)` oder `opt.value_or(ersatz)`.

**Frage an dich:** Wo liefern eure Funktionen `-1`, `0xFF` oder `nullptr`
für „nicht gefunden“, und wer prüft das?

### b-structured-bindings: Namen für die Teile

Pfad: [`b-structured-bindings/before`](b-structured-bindings/before/main.cpp), [`b-structured-bindings/after`](b-structured-bindings/after/main.cpp)

Minimum, Maximum und Summe eines Messblocks, dazu die Suche in einer
Registertabelle. `before` liest `mm.first`, `mm.second` und `s.min`, und der
Iterator der Suche lebt nach dem `if` weiter. `after`:

```cpp
const auto [lo, hi] = std::minmax_element(block.begin(), block.end());
if (const auto it = std::find_if(...); it != registers.end()) ...
for (const auto& [address, name] : registers) ...
```

Structured bindings funktionieren mit `std::pair`, `std::tuple`,
`std::array`, C-Arrays und Strukturen mit öffentlichen Membern. Sie
kopieren nichts, wenn man `auto&` oder `const auto&` schreibt. `if` und
`switch` mit Initialisierung (C++17) begrenzen die Lebensdauer einer
Variablen auf die Anweisung.

### c-if-constexpr: Ein Template statt vier Überladungen

Pfad: [`c-if-constexpr/before`](c-if-constexpr/before/main.cpp), [`c-if-constexpr/after`](c-if-constexpr/after/main.cpp)

`put_be` schreibt einen Wert big-endian in einen Sendepuffer, für
Aufzählungen, Ganzzahlen und `float` auf je eigenem Weg:

```text
11 Bytes: 57 12 34 FF FF FF FE 3F C0 00 00
```

`before` wählt den Weg über Überladungen mit `std::true_type` und
`std::false_type` als zusätzlichem Argument (tag dispatch). `after` hat
eine Funktion mit `if constexpr`. Die nicht gewählten Zweige werden für
den jeweiligen Typ nicht instanziiert. Ein `static_assert` im letzten
`else` lehnt alle anderen Typen ab.

Ein Unterschied, der nicht sofort auffällt: `put_be(buf, 1.5)` mit einem
`double` übersetzt in `before`. Der `double` wird still in den `float` der
passenden Überladung umgewandelt und als 4 Byte gesendet. In `after`
schlägt der `static_assert` an.

**Frage an dich:** Wo in eurem Code gibt es Makros oder Überladungen, die
nur dazu da sind, je nach Typ etwas anderes zu tun?

### d-ctad-attributes: Die Kleinigkeiten

Pfad: [`d-ctad-attributes/before`](d-ctad-attributes/before/main.cpp), [`d-ctad-attributes/after`](d-ctad-attributes/after/main.cpp)

Ein kleiner UART-Treiber. Was sich ändert:

| C++14 | C++17 |
|---|---|
| `namespace drv { namespace uart {` | `namespace drv::uart {` |
| `static const` im Header (eine Kopie je Übersetzungseinheit) | `inline constexpr` (eine für das Programm) |
| `std::lock_guard<std::mutex> lock{m_};` | `std::lock_guard lock{m_};` |
| Kommentar „Rückgabewert prüfen!“ | `[[nodiscard]]` |
| `/* fallthrough */` | `[[fallthrough]];` |
| `(void)ok;` gegen die Warnung mit `NDEBUG` | `[[maybe_unused]]` |
| `std::make_pair(a, b)` | `return {a, b};` oder `std::pair{a, b}` |

Die Ausgabe von `after` hat eine Zeile mehr: `Baud 0 abgelehnt`. In
`before` wird der Rückgabewert des ersten `configure` ignoriert, ohne dass
es jemand merkt. In `after` warnt der Compiler, also muss man ihn
auswerten.

CTAD hat eine Falle: `std::array frame{0x02, 0x41, 0x03}` ist ein
`std::array<int, 3>`, kein Array von Bytes. Wo der Elementtyp zählt,
schreibt man ihn hin.

## Welche Toolchain was kann

Die Angaben sind nach meinem Kenntnisstand und nicht auf den Kursrechnern
geprüft. Maßgeblich ist der älteste Compiler, mit dem ein Projekt noch
gebaut wird.

| | GCC | MSVC |
|---|---|---|
| Sprachkern C++17 vollständig | 7 | 19.14 (VS 2017 15.7) |
| `optional`, `string_view`, `variant` | 7 | 19.10 (VS 2017 15.0) |
| `from_chars` für Ganzzahlen | 8 | 19.14 |
| `from_chars` für Gleitkomma | 11 | 19.24 (VS 2019 16.4) |
| C++17 ohne Schalter | ab 11 (vorher `-std=c++17` nötig) | nie (`/std:c++17` nötig) |

CMake setzt den Schalter über `target_compile_features(... cxx_std_17)`,
wie in allen Teilprojekten dieses Kurses.

## Übung

Pfad: [`exercises/10-cpp17-delta`](../../exercises/10-cpp17-delta/). Aufgabenstellung in
[`task.md`](../../exercises/10-cpp17-delta/task.md), Startpunkt in
[`start/`](../../exercises/10-cpp17-delta/start/main.cpp).

Ein Telemetrie-Protokoll im C++14-Stil. Du bringst es auf C++17, ohne die
Ausgabe zu ändern: `optional` statt Ausgabeparameter, `if constexpr` statt
tag dispatch, structured bindings statt `pair`, und die Kleinigkeiten.

## Stolpersteine

**`optional` und Referenzen.** `std::optional<T&>` gibt es in C++17
nicht. Für „vielleicht ein Verweis“ bleibt ein Zeiger (`T*`, `nullptr`
heißt keiner).

**`*opt` ohne Prüfung ist undefined behavior,** wenn kein Wert da ist. Das
ist der Preis dafür, dass `*opt` nichts kostet.

**Structured bindings kopieren mit `auto`.** `auto [a, b] = s;` legt eine
Kopie von `s` an und bindet die Namen daran. `auto& [a, b] = s;` bindet an
`s` selbst. Die Namen sind keine eigenen Variablen; in C++17 kann ein
Lambda sie nicht erfassen (das kam mit C++20).

**`if constexpr` braucht ein Template.** Außerhalb eines Templates werden
beide Zweige übersetzt, und beide müssen gültig sein.

**CTAD leitet aus den Argumenten ab, nicht aus der Absicht.**
`std::array{1, 2}` ist `std::array<int, 2>`, `std::vector v{5, 1}` ist ein
Vektor mit zwei Elementen. Im Zweifel den Typ hinschreiben.

**`[[nodiscard]]` ist eine Warnung, kein Fehler.** Wer Warnungen nicht als
Fehler behandelt, übersieht sie genauso wie den Kommentar.

## Diskussionspunkte

**„Unser Compiler kann nur C++14.“** Dann bleibt der größte Teil des Kurses
trotzdem gültig: RAII, Wertsemantik, Move, starke Typen, `constexpr`,
Algorithmen, `lock_guard` sind C++11/14. Von C++17 lassen sich einige
Bibliotheksteile nachrüsten (eigenes `optional`, eigene `Span` wie in 07).
Die Sprachmittel aus b bis d nicht.

**„Was davon lohnt sich am meisten?“** Nach meiner Einschätzung:
`optional` für jede Funktion, die etwas suchen, lesen oder parsen kann,
und `[[nodiscard]]` für jede Funktion, deren Ergebnis ein Fehlercode ist.
Beide kosten nichts und finden Fehler.

**Die Abschlussfrage für den Kurs:** Welche drei Dinge aus diesen fünf
Tagen nehmt ihr in euer nächstes Code-Review mit?
