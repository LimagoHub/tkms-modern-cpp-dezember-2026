# 08-undefined-behavior

## Worum es geht

„Ich weiß, was der Compiler daraus macht“ war ein brauchbares Modell, solange
Compiler Quelltext Zeile für Zeile übersetzt haben. Heute optimieren sie auf
Grundlage dessen, was der Standard garantiert, und für Programme mit
undefined behavior garantiert er nichts. Der Compiler darf annehmen, dass
es nicht vorkommt, und daraus Schlüsse ziehen: Eine Prüfung, die nur bei
signed overflow wahr wäre, ist immer falsch und fällt weg. Ein Schreibzugriff
über `float*` ändert kein `uint32_t`, also muss man es nicht neu laden.

Das Tückische daran: Im Debug-Build (`-O0`) passiert nichts davon. Der Code
tut, was er zu tun scheint, und erst `-O2` zeigt den Fehler. Der Blick in
den Disassembler des Debug-Builds beweist deshalb nichts.

Dieser Baustein ist für die Skeptiker der wichtigste, und der einzige, der
mit Messung statt mit Geschmack argumentiert. Er hat zwei Teile:

1. **Drei Arten undefined behavior**, die unter Optimierung sichtbar werden:
   signed overflow, strict aliasing, lifetime.
2. **Der Nachweis, dass die modernen Konstrukte nichts kosten**, im
   Verzeichnis [`godbolt/`](godbolt/README.md).

Werkzeuge dazu: Warnstufen, Sanitizer, Compiler Explorer.

## Die Denkumstellung

Die alte Frage lautet: *Was macht die Maschine mit diesem Code?*

Die neue Frage lautet: *Was garantiert der Standard für diesen Code?* Ein
Programm mit undefined behavior hat keine Bedeutung, die man nachprüfen
könnte. Dass es heute läuft, sagt nichts über den nächsten Compiler, die
nächste Optimierungsstufe oder die nächste Zeile Code daneben.

Drei Verschiebungen gehören dazu:

- **Prüfen vor dem Rechnen, nicht danach.** Ob eine Addition überläuft,
  prüft man, bevor man addiert.
- **Bits mit `memcpy` umdeuten, nicht mit Zeigern.** Der Compiler macht
  daraus denselben einen Befehl.
- **Lebensdauer ist Teil des Vertrags.** Eine Referenz ist nur so gut wie
  das Objekt dahinter.

## Beispiele

Jedes Beispiel ist ein eigenständiges Teilprojekt. Alle drei `before`
zeigen den Effekt lokal: einmal mit dem Preset `mingw-debug`, einmal mit
`mingw-release` bauen und die Ausgaben vergleichen. Im Kopfkommentar jeder
Datei steht, wie man es im Compiler Explorer sieht.

### a-signed-overflow: Die Prüfung, die verschwindet

Pfad: [`a-signed-overflow/before`](a-signed-overflow/before/main.cpp), [`a-signed-overflow/after`](a-signed-overflow/after/main.cpp)

Ein Bytezähler prüft auf Überlauf, wie man es aus C kennt: erst addieren,
dann vergleichen, ob die Summe kleiner geworden ist.

```text
mingw-debug:   add(10) bei INT_MAX-5: abgelehnt, Zaehler 2147483642
mingw-release: add(10) bei INT_MAX-5: angenommen, Zaehler -2147483644
```

Signed overflow ist undefined behavior. Für den Compiler ist `next <
total_` deshalb dasselbe wie `len < 0`, und das ist bei `len = 10` falsch.
Die Prüfung ist weg, der Zähler läuft über.

In `after` wird vorher geprüft: `len > INT_MAX - total_`. Es entsteht nie
ein Überlauf, beide Builds lehnen ab.

Frage im Seminar: Wie viele Überlaufprüfungen dieser Form gibt es in eurem
Code, und mit welcher Optimierungsstufe wird ausgeliefert?

### b-strict-aliasing: Der Wert, der nicht neu geladen wird

Pfad: [`b-strict-aliasing/before`](b-strict-aliasing/before/main.cpp), [`b-strict-aliasing/after`](b-strict-aliasing/after/main.cpp)

`stamp` schreibt eine Kennung als `uint32_t` in einen Slot, dann einen
Messwert als `float` an dieselbe Stelle, und liefert das Wort zurück:

```text
mingw-debug:   gesendet: 0x3F800000 (erwartet 0x3F800000, die Bits von 1.0f)
mingw-release: gesendet: 0xA5A5A5A5 (erwartet 0x3F800000, die Bits von 1.0f)
```

Nach der strict-aliasing-Regel kann ein Schreibzugriff über `float*` kein
`uint32_t` ändern. Der Compiler gibt deshalb den Wert zurück, den er selbst
gerade geschrieben hat, ohne neu zu laden.

In `after` hat der Slot nur einen Typ, und die Bits des `float` kommen mit
`std::memcpy` hinein. Im Compiler Explorer ist `float_bits` bei `-O2` ein
einziger Befehl (siehe `godbolt/05-float-bits`). Ab C++20 gibt es dafür
`std::bit_cast`.

Frage im Seminar: Wo in eurem Protokollcode wird ein Puffer über
`reinterpret_cast` oder einen C-Cast als anderer Typ gelesen?

### c-lifetime: Die Referenz, die länger lebt als ihr Objekt

Pfad: [`c-lifetime/before`](c-lifetime/before/main.cpp), [`c-lifetime/after`](c-lifetime/after/main.cpp)

`upper` gibt eine Referenz auf ein Member zurück, damit nichts kopiert
wird. Aufgerufen wird sie mit einem temporären Objekt, das am Ende der
Zeile stirbt:

```text
mingw-debug:   Obergrenze: 20 (erwartet 20), scratch[7] = -7
mingw-release: Obergrenze: 0 (erwartet 20), scratch[7] = -7
```

Im Debug-Build steht der alte Wert noch auf dem Stack. Im Release-Build hat
der Compiler den Speicher anders verwendet.

```mermaid
sequenceDiagram
    participant M as main
    participant L as temporäres Limits
    participant H as hi : const int&
    M->>L: read_limits() liefert {10, 20}
    activate L
    M->>H: upper(...) bindet hi an L.hi
    Note over M,H: Ende des vollständigen Ausdrucks, also beim Semikolon
    M->>L: Temporäres Objekt wird zerstört
    deactivate L
    M->>M: scratch[] belegt den Stack neu
    M->>H: printf liest hi
    Note over H: undefined behavior: hi zeigt in ein totes Objekt
```

Eine `const`-Referenz verlängert die Lebensdauer eines temporären Objekts nur, wenn sie direkt daran gebunden wird (`const Limits& l = read_limits();`). Hier steht `upper` dazwischen. Der Compiler sieht nur, dass eine Referenz zurückkommt, nicht, worauf sie zeigt.

In `after` gibt `upper` einen `int` zurück. Wer eine Referenz braucht,
hält das Ergebnis von `read_limits()` in einer eigenen Variablen; die lebt
bis zum Ende des Blocks, und eine Referenz in sie hinein ist sicher. GCC ab 13 warnt
bei der `before`-Fassung mit `-Wdangling-reference`, das in `-Wall`
enthalten ist. `before` baut ohne Warnstufe, deshalb sieht man dort nichts.

Frage im Seminar: Wo gebt ihr Referenzen zurück, „damit nichts kopiert
wird“? Wie groß ist das, was dabei nicht kopiert wird?

### godbolt: Was moderne Konstrukte kosten

Pfad: [`godbolt/`](godbolt/README.md)

Fünf Paare klassisch gegen modern, ohne `main`, zum Vergleichen im
Compiler Explorer oder lokal mit `g++ -O2 -S`: `unique_ptr` gegen
`fclose` von Hand, `std::array` gegen C-Array, `count_if` gegen Schleife,
starke Typen gegen `int`, `memcpy` gegen umgedeuteten Zeiger. Bei `-O2`
ist der Code gleich oder bis auf Registernamen gleich. Die Tabelle mit den
Ergebnissen steht in der README dort.

## Werkzeuge

Was es auf den Kursrechnern gibt, geprüft auf dem Trainerrechner
(Windows 11, MinGW-GCC 13.1, MSVC 19.41):

| Werkzeug | MinGW-GCC | MSVC | findet hier |
|---|---|---|---|
| Warnungen (`-Wall -Wextra`, `/W4`) | ja | ja | c (GCC 13: `-Wdangling-reference`) |
| UBSan mit Meldung | nein, MinGW liefert keine `libubsan` | nein | – |
| UBSan im Trap-Modus | ja: Absturz ohne Meldung (0xC000001D) | nein | a |
| AddressSanitizer | nein, MinGW liefert keine `libasan` | ja, `/fsanitize=address` | c (nicht geprüft, siehe Trainerfassung) |
| strict aliasing | `-Wstrict-aliasing=1` oder `=2`, sonst nichts | nichts | b |

Dafür gibt es zwei Presets in jedem Teilprojekt:

- **`mingw-ubsan`**: `-fsanitize=undefined -fsanitize-undefined-trap-on-error`,
  Build-Typ `RelWithDebInfo`. Bei undefined behavior, das UBSan erkennt,
  bricht das Programm mit einer ungültigen Instruktion ab. Wo, zeigt der
  Debugger in CLion.
- **`msvc-asan`**: `/fsanitize=address`, Build-Typ `RelWithDebInfo`
  (`/RTC1` aus dem Debug-Build verträgt sich nicht mit ASan). Zum Starten
  muss `clang_rt.asan_dynamic-x86_64.dll` gefunden werden. Sie liegt im
  selben Verzeichnis wie `cl.exe`. In CLion: Run Configuration,
  Environment, `PATH` um dieses Verzeichnis ergänzen.

Kein Werkzeug findet alles. Strict aliasing findet keins davon zuverlässig.
Und kein Werkzeug ersetzt die Frage, was der Standard garantiert.

## Übung

Pfad: [`exercises/08-undefined-behavior`](../../exercises/08-undefined-behavior/). Aufgabenstellung in
[`task.md`](../../exercises/08-undefined-behavior/task.md), Startpunkt in
[`start/`](../../exercises/08-undefined-behavior/start/main.cpp).

Ein Telemetrie-Modul rechnet im Debug-Build richtig und im Release-Build
nicht. Drei Stellen, drei Arten undefined behavior. Du findest sie mit
dem Vergleich der Builds, mit Warnungen und mit den Sanitizer-Presets, und
beseitigst sie.

## Stolpersteine

**Unsigned ist nicht undefined.** Überlauf bei `unsigned` ist definiert:
Er rechnet modulo 2^n. `uint32_t`-Tickzähler, die überlaufen, sind korrekt,
und `now - start` funktioniert über den Überlauf hinweg. Undefined ist nur
der Überlauf bei vorzeichenbehafteten Typen. Aber Vorsicht: `uint16_t +
uint16_t` wird in `int` gerechnet (integral promotion, 06), und `uint16_t *
uint16_t` kann dort überlaufen.

**`-fwrapv` und `-fno-strict-aliasing`.** GCC kann beide Annahmen
abschalten. Der Linux-Kernel baut mit `-fno-strict-aliasing`. Das ist eine
Entscheidung für das ganze Projekt, keine Reparatur: Der Code bleibt nach
Standard falsch und verhält sich mit einem anderen Compiler anders.

**MSVC ist kein Beweis.** MSVC nutzt strict aliasing nach meinem
Kenntnisstand nicht für Optimierungen und streicht Überlaufprüfungen
seltener als GCC. `before` kann dort in beiden Builds richtig rechnen
(nicht geprüft). Das macht den Code nicht korrekt, es verschiebt den Fehler
auf den Tag, an dem jemand den Compiler wechselt.

**Ob es auffällt, hängt von Kleinigkeiten ab.** In der Übung liefert
dieselbe Überlaufprüfung als freie Funktion mit Referenzparameter das
richtige Ergebnis, als Methode einer Klasse das falsche. Der Compiler hat
im einen Fall die Konstanten ausgerechnet, im anderen die Annahme genutzt.
Ein Test, der durchläuft, beweist bei undefined behavior nichts.

**`std::max` gibt eine Referenz zurück.** `const int& m = std::max(a, b +
1);` bindet an ein temporäres Objekt. Als Wert übernehmen (`const int m =
...`), dann ist es egal.

**Ein Sanitizer prüft nur, was läuft.** UBSan und ASan finden Fehler auf
den Pfaden, die der Test ausführt. Ein Fehlerpfad, den kein Test erreicht,
bleibt unentdeckt.

## Diskussionspunkte

**„Ich weiß doch, was der Compiler daraus macht.“** Für den Compiler, die
Version und die Optimierungsstufe, mit denen du nachgesehen hast. Beispiel
a zeigt: Debug-Build richtig, Release-Build falsch, derselbe Compiler. Die
Frage ist nicht, ob der Compiler „das schon richtig macht“, sondern ob der
Standard es garantiert.

**„Dann bauen wir eben mit `-O0`.“** Dann kostet jedes moderne Konstrukt
Funktionsaufrufe (siehe `godbolt/`), und das undefined behavior ist
trotzdem da. Der nächste Compiler darf auch bei `-O0` optimieren, und GCC
faltet manche Ausdrücke schon im Frontend: `a + b < a` wird auch bei `-O0`
zu `b < 0`, wenn es in einem Ausdruck steht.

**„Was kostet das?“** Die Fassungen in `after` kosten nichts, was man messen
könnte: eine zusätzliche Subtraktion in a, nichts in b (derselbe Befehl),
nichts in c (ein `int` per Wert statt per Referenz ist eher billiger).

**Die Abschlussfrage für den Baustein:** Mit welcher Optimierungsstufe
testet ihr, und mit welcher liefert ihr aus? Wenn das zwei verschiedene
sind: Welcher Build ist der, den ihr getestet habt?
