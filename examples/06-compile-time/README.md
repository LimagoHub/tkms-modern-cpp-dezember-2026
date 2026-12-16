# 06-compile-time

## Worum es geht

In C ist der Präprozessor das Werkzeug für alles, was zur Übersetzungszeit
feststehen soll: Konstanten, kleine Berechnungen, generischer Code. Er
ersetzt Text, bevor der Compiler etwas sieht. Deshalb gibt es keinen Typ,
keinen Gültigkeitsbereich und keine Klammern, die man nicht selbst
hinschreibt. Generischer Code ohne Präprozessor läuft über `void*` und eine
Elementgröße, und dann weiß der Compiler nicht mehr, was in einem Puffer
steht.

Modernes C++ verlegt diese Dinge in die Sprache: `constexpr` (C++11) für
Konstanten und Berechnungen, `static_assert` (C++11) für Prüfungen zur
Compilezeit, Templates für generischen Code, `auto` (C++11) und die
Initialisierung mit `{}` (C++11) gegen stille Umwandlungen. Der Compiler
sieht dann, was gemeint ist, und kann prüfen.

Templates kommen hier in der Dosis vor, die man zum Lesen und Benutzen
braucht. Eigene Template-Bibliotheken zu schreiben ist nicht das Ziel.

## Die Denkumstellung

Die alte Frage lautet: *Wie bekomme ich das zur Übersetzungszeit hin?* Die
Antwort war ein Makro.

Die neue Frage lautet: *Was weiß ich schon zur Übersetzungszeit, und kann
der Compiler es prüfen?* Wenn ja, ist es `constexpr`, und die Prüfung ist
ein `static_assert`.

Drei Verschiebungen gehören dazu:

- **`constexpr` statt `#define`.** Typ, Gültigkeitsbereich, Auswertung
  genau einmal, im Debugger sichtbar.
- **Template statt `void*`.** Der Elementtyp ist Teil des Typs, falsche
  Elemente sind ein Compilefehler.
- **`auto` und `{}` gegen stille Umwandlungen.** `auto` übernimmt den Typ
  des Ausdrucks, `{}` lehnt verlustbehaftete Umwandlungen ab. Wo umgewandelt
  werden muss, steht ein `static_cast`.

## Beispiele

Jedes Beispiel ist ein eigenständiges Teilprojekt.

### a-macros-constexpr: Was der Präprozessor ersetzt

Pfad: [`a-macros-constexpr/before`](a-macros-constexpr/before/main.cpp), [`a-macros-constexpr/after`](a-macros-constexpr/after/main.cpp)

Drei Makros, drei Fehler:

```text
Ringpuffer fuer 2 Frames: 68 Bytes (erwartet 128)
SQUARE(i++) = 12, i = 5 (erwartet 9 und 4)
MAX(read_sensor(), 15) = 22 nach 2 Lesevorgaengen (erwartet 21 nach 1)
```

`2 * FRAME_SIZE` wird zu `2 * 4 + 60`. `SQUARE(i++)` erhöht `i` zweimal ohne
festgelegte Reihenfolge, das ist undefined behavior, und 12 ist nur eins
von mehreren möglichen Ergebnissen. `MAX` ruft `read_sensor()` zweimal auf.

In `after` sind die Konstanten `constexpr`, `square` eine
`constexpr`-Funktion, `MAX` ist `std::max`. Ein `static_assert` prüft die
Framegröße beim Übersetzen. Alle drei Ergebnisse stimmen.

Frage im Seminar: Welcher der drei Fehler wäre bei euch im Review
aufgefallen, und an welcher Stelle hätte man suchen müssen?

### b-silent-conversions: Umwandlungen, die niemand sieht

Pfad: [`b-silent-conversions/before`](b-silent-conversions/before/main.cpp), [`b-silent-conversions/after`](b-silent-conversions/after/main.cpp)

Drei Umwandlungen, die ohne Warnstufe kommentarlos durchgehen:

```text
Gesamtlaenge: 2 (erwartet 65538)
offset < count: nein (erwartet ja)
Tastgrad: 28 % (erwartet 29)
```

Die Summe zweier kleiner Typen wird in 16 Bit abgeschnitten. `-1` wird
für den Vergleich in `unsigned` umgewandelt und ist dann 4294967295.
`0.29 * 100` ist in `double` knapp unter 29 und wird beim Umwandeln nach
`int` abgeschnitten.

In `after` behält `auto` den Typ der Summe (`int`), Zähler und Abstände
sind vorzeichenbehaftet, und das Runden steht mit `std::lround` (C++11) im
Code. Als Kommentar steht jeweils die Fassung mit `{}`, die der Compiler
ablehnt oder anmahnt.

Frage im Seminar: `auto` hat hier einen Fehler verhindert. Wo würde `auto`
einen verstecken?

### c-generic-buffer: Template statt void*

Pfad: [`c-generic-buffer/before`](c-generic-buffer/before/main.cpp), [`c-generic-buffer/after`](c-generic-buffer/after/main.cpp)

Ein Ringpuffer als Klasse ohne Template (C++98-Stil, „Templates blähen
auf“) speichert beliebige Elemente über `void*` und eine
Elementgröße. Er wird für `int16_t` angelegt, und jemand legt ein `Sample`
hinein. Es werden 2 Bytes kopiert, der Rest geht verloren:

```text
timestamp=1000 value=0 (erwartet 1000 und 42)
```

In `after` ist `RingBuffer<T, N>` ein Klassentemplate mit einem
`std::array<T, N>` als Speicher. Elementtyp und Kapazität gehören zum Typ,
ein `Sample` in einen `RingBuffer<int16_t, 8>` zu legen ist ein
Compilefehler. `pop` liefert ein `std::optional<T>` (C++17). Der Puffer
liegt vollständig im Objekt, ohne Heap: `sizeof(RingBuffer<int16_t, 8>)`
ist 32 Bytes.

Frage im Seminar: Wie viel Code erzeugt der Compiler für
`RingBuffer<int16_t, 8>` und `RingBuffer<Sample, 8>` zusammen, verglichen
mit der `void*`-Fassung?

## Übung

Pfad: [`exercises/06-compile-time`](../../exercises/06-compile-time/). Aufgabenstellung in
[`task.md`](../../exercises/06-compile-time/task.md), Startpunkt in
[`start/`](../../exercises/06-compile-time/start/main.cpp).

Ein UART wird über Makros konfiguriert, wie in vielen Hersteller-Headern.
Drei der vier ausgegebenen Werte sind falsch, der vierte ist ungültig. Du
ersetzt die Makros durch `constexpr`, `constexpr`-Funktionen und ein
`enum class` und lässt den Compiler prüfen, was sich prüfen lässt.

## Stolpersteine

**`constexpr`-Funktionen in C++11 sind eng.** In C++11 darf der Rumpf nur
aus einem `return` bestehen. Ab C++14 sind Schleifen, lokale Variablen und
mehrere Anweisungen erlaubt. Bei älteren Toolchains im Zoo den Standard
prüfen.

**`constexpr` heißt „kann“, nicht „muss“.** Eine `constexpr`-Funktion wird
nur dann zur Compilezeit ausgewertet, wenn das Ergebnis dort gebraucht wird
(`static_assert`, Arraygröße, `constexpr`-Variable). Mit Laufzeitargumenten
läuft sie zur Laufzeit wie jede andere Funktion.

**`constexpr`-Funktionen: was der Standard im Rumpf erlaubt.** C++11:
ein `return`, Verzweigung nur mit `?:`, Wiederholung nur als Rekursion,
keine lokalen Variablen, Memberfunktionen sind implizit `const`. C++14:
lokale Variablen (initialisiert, nicht `static`), `if`, `switch`,
Schleifen, mehrere `return`, Objekte dürfen verändert werden, das
implizite `const` fällt weg. C++17: `constexpr`-Lambdas, `if constexpr`,
schreibender Zugriff auf `std::array`, `std::string_view`. Bis C++17 nie
erlaubt: `goto`, `try`, `virtual`, `new`, `static`-Variablen,
uninitialisierte Variablen, Objekte mit eigenem Destruktor. Die
vollständige Tabelle samt Standardbibliothek und Compilerversionen steht
im Konzeptheft, Kapitel Compilezeit.

**Das implizite `const` aus C++11.** Wer
`constexpr auto get(int i) -> unsigned { return d[i]; }` unter C++11
schreibt, bekommt eine `const`-Memberfunktion. Ab C++14 ist sie es nicht
mehr, und Aufrufe auf `constexpr`-Objekten brechen beim Umstellen des
Standards. `const` immer ausschreiben.

**Jede `constexpr`-Funktion braucht ein `static_assert`.** Eine Funktion,
die nie konstant ausgewertet werden kann (etwa weil sie `printf` aufruft),
ist nach Standard fehlerhaft, aber ohne Diagnosepflicht. GCC 13 übersetzt
sie kommentarlos. Erst ein Aufruf im `static_assert` zeigt, ob das
`constexpr` hält. Derselbe Aufruf findet auch undefined behavior wie
Überlauf oder Zugriff hinter ein Array, denn zur Compilezeit ist das ein
Fehler, zur Laufzeit nicht.

**`static constexpr`-Member und der Linker.** Bis C++14 ist ein
`static constexpr`-Datenmember nur deklariert. Wird er an eine Referenz
gebunden, etwa in `std::min(n, Uart::fifo_depth)`, meldet der Linker
`undefined reference`, mit GCC 13 im Debug-Build, mit `-O2` oft nicht. Ab
C++17 ist der Member implizit `inline`.

**Was GCC kann, kann MSVC nicht unbedingt.** GCC rechnet
`constexpr double r = std::sqrt(2.0);` als Erweiterung aus, auch mit
`-pedantic-errors`. Nach Standard ist das bis C++23 nicht erlaubt, MSVC
lehnt es ab. Die Gegenprobe mit MSVC gehört zu jedem `constexpr`-Code,
der in den Compiler-Zoo geht.

**Prüfen ohne Exceptions.** Im Fehlerzweig einer `constexpr`-Funktion
steht ein Aufruf einer gewöhnlichen Funktion, etwa
`baud == 0 ? (config_fault("baud == 0"), 0u) : ...`. Zur Compilezeit
wird daraus ein Übersetzungsfehler, zur Laufzeit läuft die
Fehlerbehandlung. Das geht ab C++11 und mit `-fno-exceptions`.

**Konstanten in Headern.** Eine `constexpr`-Variable im Namensraum hat
interne Bindung, jede Übersetzungseinheit bekommt eine eigene Kopie. Für
einfache Werte ist das egal. Wer genau ein Objekt will, schreibt ab C++17
`inline constexpr`.

**`auto` übernimmt den Typ, nicht die Absicht.** `auto n = v.size();` ist
`std::size_t`, `auto x = 0.29f * 100;` ist `float`, `auto p = &buf[0];` ist
ein Zeiger. Bei Proxy-Typen wie `std::vector<bool>` ist `auto b = v[0];` gar
kein `bool`. `auto` schützt vor ungewollter Umwandlung bei der
Initialisierung, nicht vor falscher Arithmetik.

**Verengung mit `{}`: Fehler oder Warnung.** Mit konstanten Werten ist
`std::uint16_t x{70000};` bei GCC ein Fehler. Mit Laufzeitwerten gibt GCC
eine Warnung aus (`-Wnarrowing`, standardmäßig an), obwohl der Standard das
Programm für fehlerhaft erklärt. Mit `-pedantic-errors` wird daraus ein
Fehler.

**`{}` oder `()`: die Regel im Kurscode.** Im `after`- und
`solution`-Code wird mit `{}` initialisiert, in der Initialisierungsliste
eines Konstruktors genauso wie bei Variablen und Temporärobjekten:
`fd_{hw::dev_open(addr)}`, `Device dev{addr};`, `FilePtr{f}`. Der Gewinn:
Liefert `dev_open` eines Tages `long` oder wird `fd_` ein `int16_t`, meldet
sich der Compiler, statt still abzuschneiden. Nebenbei verschwindet der
„most vexing parse“: `Device dev();` deklariert eine Funktion,
`Device dev{};` ein Objekt. Runde Klammern bleiben nur, wo `{}` etwas
anderes bedeutet:

- **Container mit `std::initializer_list`-Konstruktor.**
  `std::vector<int> v{3};` ist ein Element mit Wert 3, `v(3)` sind drei
  Nullen. `std::vector<unsigned char> block(4096, 0x5A);` (Anhang A3)
  muss deshalb rund bleiben, mit `{}` wären es zwei Elemente. Im Kurscode
  stehen Container deshalb immer mit `()`, auch dort, wo `{}` dasselbe
  täte, damit man beim Lesen nicht nachdenken muss.
- **`std::array` aus einem anderen `std::array`.** `payload{o.payload}`
  kopiert mit GCC 13 auch im C++11-Modus, ältere Compiler haben es als
  Aggregat-Initialisierung des ersten Elements gelesen (Core Issue 1467,
  als Defekt nachträglich für C++11 behoben). Im Kurscode steht hier `()`.

Zwei Dinge, die bei älteren Toolchains anders sind: `auto x{1};` war bis
C++14 nach Standard eine `std::initializer_list<int>`, seit N3922 (C++17,
von GCC ab Version 5 auch in den älteren Modi angewandt) ist es ein `int`.
Und ein Referenz-Member mit `{}` initialisiert hat in C++11 nach der
ursprünglichen Formulierung ein temporäres Objekt gebunden statt des
Arguments (Core Issue 1288, behoben in C++14). Wer im Zoo C++11-Compiler
von vor 2014 hat, schreibt Referenz-Member mit `()`.

**Makros sind nicht weg.** `#include`, Include-Guards, bedingte
Übersetzung (`#ifdef`) und Hersteller-Header bleiben. Ersetzt werden
Konstanten, Berechnungen und generischer Code.

## Diskussionspunkte

**„Makros kann ich lesen, Templates nicht.“** `RingBuffer<T, N>` hat
gut 20 Zeilen und keine einzige Template-Technik außer zwei Parametern. Lesen
und benutzen reicht für dieses Seminar. Was Templates unlesbar macht,
sind Bibliotheken, die Templates selbst zum Programmieren benutzen, und die
muss niemand schreiben, der einen Ringpuffer braucht.

**„`auto` versteckt den Typ.“** Ja, und das ist manchmal gut und manchmal
schlecht. Gut, wenn der Typ eh im selben Ausdruck steht oder wenn der genaue
Typ gerade der Punkt ist (`auto total = a + b;` statt einer Umwandlung, die
abschneidet). Schlecht, wenn der Leser den Typ zum Verstehen braucht und er
nirgends steht. Die IDE zeigt ihn an, aber im Review gibt es keine IDE.

**„Templates blähen den Code auf.“** Jede Instanz ist eigener Code. Bei
`RingBuffer` sind das wenige Instruktionen pro Elementtyp, und die
`void*`-Fassung hat dafür `memcpy` mit Laufzeitgröße. Nachmessen statt
vermuten: `size` auf beide Programme.

**Die Abschlussfrage für den Baustein:** Such in deinem Projekt ein
funktionsartiges Makro. Ist jedes Argument geklammert, und wird jedes genau
einmal ausgewertet?
