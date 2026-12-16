# 05-error-handling

## Worum es geht

Im klassischen C-Stil besteht Fehlerbehandlung zum größten Teil aus
Aufräumen. Jeder Fehlerpfad muss alles freigeben, was bis dahin belegt
wurde, in der richtigen Reihenfolge. Mit `goto cleanup` oder verschachtelten
`if` geht das, solange niemand die Funktion ändert. Kommt ein neuer
Fehlerpfad dazu, muss der Autor wissen, was an dieser Stelle schon belegt
ist. Vergisst er es, bleibt eine Sperre gehalten oder ein Deskriptor offen.

Dieser Baustein baut auf 01 auf: Wenn jede Ressource einem Objekt gehört,
gibt es keinen Aufräumcode mehr in den Fehlerpfaden. Das gilt unabhängig
davon, wie der Fehler transportiert wird. Fehlercodes und Exceptions werden
hier gleichrangig behandelt. Welches von beiden ein Projekt benutzt, ist
eine Randbedingung, keine Qualitätsfrage.

## Die Denkumstellung

Die alte Frage lautet: *Was muss ich an dieser Stelle aufräumen?* Sie stellt
sich an jedem Fehlerpfad neu.

Die neue Frage lautet: *Wem gehört die Ressource?* Sie stellt sich einmal,
beim Belegen. Danach ist jeder Fehlerpfad ein `return` oder ein `throw`.

Drei Dinge gehören dazu:

- **Aufräumen ist Sache der Destruktoren.** In umgekehrter Reihenfolge des
  Anlegens, auf jedem Weg aus der Funktion.
- **Erst rechnen, dann festschreiben.** Wer an einer Kopie arbeitet und das
  Ergebnis erst am Ende übernimmt, hinterlässt bei einem Fehler nichts
  Halbes.
- **Ein Konstruktor ohne Exceptions kann nicht scheitern.** Hängt die
  Invariante von der Hardware ab, prüft eine Fabrikfunktion vorher und
  liefert „vielleicht ein Objekt“.

## Beispiele

Jedes Beispiel ist ein eigenständiges Teilprojekt.

### a-cleanup-cascade: Aufräumen auf jedem Fehlerpfad

Pfad: [`a-cleanup-cascade/before`](a-cleanup-cascade/before/main.cpp), [`a-cleanup-cascade/after`](a-cleanup-cascade/after/main.cpp), C-Schicht in [`hw.hpp`](a-cleanup-cascade/before/hw.hpp)

`read_block` sperrt den Bus, öffnet ein Gerät, holt einen Puffer aus einem
Pool und liest. `before` räumt im C-Stil mit `goto` auf. Die
Prüfsummen-Kontrolle wurde später eingebaut, mit einem schlichten
`return`:

```text
Adresse 1: rc=0 sum=2720
Adresse 3: rc=-1 sum=0
Adresse 5: rc=-3 sum=0
Adresse 7: rc=-4 sum=0
belegt geblieben: Sperren 1, Deskriptoren 1, Puffer 1
```

`after` benutzt drei RAII-Hüllen ([`raii.hpp`](a-cleanup-cascade/after/raii.hpp)):
`BusLock`, `Device` und einen `std::unique_ptr` mit Deleter für den Puffer.
Jeder Fehlerpfad ist ein `return`, der Fehler ist ein `enum class` in einem
kleinen Ergebnis-`struct`. Am Ende ist nichts belegt. Das Beispiel baut auch
mit `-fno-exceptions`.

Frage im Seminar: Was hätte der Autor der Prüfsummen-Kontrolle in `before`
wissen müssen, um es richtig zu machen? Und in `after`?

### b-exceptions: Ablauf und Fehlerbehandlung getrennt

Pfad: [`b-exceptions/demo`](b-exceptions/demo/main.cpp), Hüllen in [`raii.hpp`](b-exceptions/demo/raii.hpp), Exceptions in [`errors.hpp`](b-exceptions/demo/errors.hpp)

Dieselbe Aufgabe mit Exceptions. Damit Ablauf und Fehlerbehandlung
wirklich getrennt sind, prüfen die RAII-Hüllen das Ergebnis der C-Funktion
selbst und werfen: Der Konstruktor von `Device` wirft, wenn das Gerät nicht
antwortet, `take_buffer` wirft, wenn kein Puffer frei ist. `read_block`
enthält danach keine einzige Prüfung mehr:

```cpp
auto read_block(int addr) -> int {
    BusLock lock;
    Device dev{addr};
    PoolBuffer buf = take_buffer();
    dev.read(*buf);
    return checksum(*buf);
}
```

`read_all` liest mehrere Sensoren und summiert, ebenfalls ohne Prüfung.
Behandelt wird an genau einer Stelle, in `main`, die entscheidet, was bei
einem Fehler zu tun ist.

Damit `main` überhaupt entscheiden kann, muss der Fehler sagen, was
passiert ist. Ein `std::runtime_error` mit Text sagt das nur einem
Menschen. Deshalb werfen die Hüllen fachliche Exceptions:

```text
std::runtime_error
└── MeasurementError          alles, was beim Messen schiefgehen kann
    ├── SensorError           ein Sensor ist betroffen, trägt die Adresse
    │   └── ChecksumError     Sensor antwortet, Daten sind verfälscht
    └── BufferExhausted       das System hat keinen Puffer frei
```

Die Unterscheidung ist eine fachliche, keine technische: Ein Sensorfehler
betrifft eine Adresse, die Messung könnte ohne sie weitergehen. Ein
Prüfsummenfehler ist ein Sensorfehler, bei dem ein zweiter Versuch helfen
kann. Kein freier Puffer betrifft das ganze System. `main` fängt
gestaffelt, das Spezifische vor dem Allgemeinen, und reagiert je Fall
anders:

```cpp
try {
    std::printf("%-9s: Summe %d\n", m.name, read_all(m.addrs, m.n));
} catch (const ChecksumError& e) {
    // Messung wiederholen
} catch (const SensorError& e) {
    // Sensor e.address() sperren, Wartung melden
} catch (const BufferExhausted& e) {
    // System überlastet, Messung verschieben
} catch (const MeasurementError& e) {
    // später hinzugekommene Fehlerarten
}
```

```text
gut      : Summe 5504
mit 3    : Sensor 3, Geraet antwortet nicht -> Sensor sperren, Wartung melden
mit 5    : Sensor 5, Lesefehler -> Sensor sperren, Wartung melden
mit 7    : Sensor 7, Pruefsumme falsch -> Messung wiederholen
Pool voll: kein Puffer frei -> System ueberlastet, Messung verschieben
belegt geblieben: Sperren 0, Deskriptoren 0, Puffer 0
```

Die Reihenfolge der `catch` zählt: Der erste passende gewinnt. Stünde
`SensorError` vor `ChecksumError`, käme der zweite nie zum Zug. GCC warnt
davor (`exception of type 'ChecksumError' will be caught by earlier
handler`), MSVC mit C4286. Die Hierarchie ist die einzige Vererbung in
diesem Baustein. Sie dient nicht der Wiederverwendung, sondern dem
Fangen: Wer nur „Messung kaputt“ wissen will, fängt `MeasurementError`,
wer die Adresse braucht, `SensorError`.

Der Fehlerpfad für Sensor 5, bei dem `dev.read` wirft:

```mermaid
sequenceDiagram
    participant M as main, try/catch
    participant A as read_all
    participant R as read_block(5)
    M->>A: read_all(bad, 3)
    A->>R: read_block(5)
    activate R
    R->>R: BusLock lock: bus_lock
    R->>R: Device dev{5}: dev_open
    R->>R: take_buffer(): buf_take
    R->>R: dev.read wirft „Lesefehler“
    Note over R: stack unwinding, rückwärts zur Konstruktion
    R->>R: ~PoolBuffer: buf_give
    R->>R: ~Device: dev_close
    R->>R: ~BusLock: bus_unlock
    deactivate R
    R--xA: Exception, kein return
    A--xM: Exception, read_all bricht ab
    M->>M: catch (SensorError): Sensor 5 sperren
```

Die Aufräumarbeit ist dieselbe wie in `a-cleanup-cascade/after` bei einem `return`, nur der Weg hinaus ist ein anderer. Würfe dagegen schon der Konstruktor von `Device`, liefe `~Device` nicht: Ein Objekt, dessen Konstruktor nicht fertig geworden ist, wird nicht zerstört. Aufgeräumt würde dann nur `BusLock`, und mehr ist zu diesem Zeitpunkt auch nicht zu tun.

Fragen im Seminar: Wo steht in `b-exceptions` noch ein `if`, das einen
Fehler erkennt, und warum dort? Und: Was müsste sich ändern, wenn ein
fehlerhafter Sensor übersprungen statt die ganze Messung abgebrochen werden
soll? Welche Exception darf `read_all` dafür fangen, und welche nicht?

### c-commit-rollback: Nichts Halbes hinterlassen

Pfad: [`c-commit-rollback/before`](c-commit-rollback/before/main.cpp), [`c-commit-rollback/after`](c-commit-rollback/after/main.cpp), [`c-commit-rollback/after-two-phase`](c-commit-rollback/after-two-phase/main.cpp), [`c-commit-rollback/after-swap`](c-commit-rollback/after-swap/main.cpp)

Eine Tabelle mit vier Verstärkungen wird mit einem Satz Änderungen
aktualisiert. Der dritte Eintrag ist ungültig. In `before` sind danach die
ersten beiden Änderungen übernommen, die letzten nicht:

```text
apply: abgelehnt
  Verstaerkungen: 4 8 1 1
```

In `after` arbeitet `apply` an einer Kopie und übernimmt sie erst, wenn
alles geprüft ist. Bei einem Fehler bleibt die Tabelle `1 1 1 1`. Das ist
die Grundform, an der man das Prinzip am leichtesten sieht.

Hier ist die Kopie aber nicht nötig, weil jeder Eintrag für sich prüfbar
ist. `after-two-phase` prüft erst alle Einträge, ohne etwas zu ändern, und
übernimmt dann alle. Das Übernehmen kann nicht scheitern, die Ausgabe ist
dieselbe, und es wird nichts kopiert.

In `after-swap` hängt die Regel vom Ergebnis ab: Die Summe aller
Verstärkungen darf 40 nicht übersteigen. Jeder einzelne Eintrag ist
gültig, erst die fertige Tabelle nicht. Dort ist die Kopie das richtige
Werkzeug: an der Kopie arbeiten, prüfen, mit `std::swap` eintauschen.

```text
apply 1: ok
  Verstaerkungen: 4 8 16 2
apply 2: abgelehnt
  Verstaerkungen: 4 8 16 2
```

Alle drei Fassungen folgen demselben Prinzip: Alles, was scheitern kann,
passiert, bevor der Zustand angefasst wird.

Frage im Seminar: Welcher Schritt darf in jeder Fassung auf keinen Fall
scheitern, und warum kann er es nicht? Woran entscheidest du, welche
Fassung passt?

### d-fallible-construction: Ein Objekt, das es nicht immer geben kann

Pfad: [`d-fallible-construction/demo`](d-fallible-construction/demo/main.cpp)

`SensorLink` hat die Invariante „das Gerät ist da und hat den Selbsttest
bestanden“. Ob das so ist, weiß man erst zur Laufzeit. Der Konstruktor ist
privat. Die Fabrikfunktion `SensorLink::open` prüft und liefert ein
`std::optional<SensorLink>` (C++17), leer, wenn es nicht geht. Sie ist
`[[nodiscard]]` (C++17), wer das Ergebnis verwirft, bekommt eine Warnung.

```text
Adresse 1: verbunden, erstes Byte 11
Adresse 3: kein Sensor
Adresse 5: kein Sensor
```

Frage im Seminar: Was sagt `std::optional` dem Aufrufer nicht, und wie
bekäme er es heraus?

## Übung

Pfad: [`exercises/05-error-handling`](../../exercises/05-error-handling/). Aufgabenstellung in
[`task.md`](../../exercises/05-error-handling/task.md), Startpunkt in
[`start/`](../../exercises/05-error-handling/start/main.cpp).

Messwerte werden in einen Flash-Slot geschrieben. Ein Schreibvorgang muss
mit genau einem `commit` oder `abort` enden, und solange er läuft, muss die
Bus-Sperre gehalten werden. Zwei Fehlerpfade halten sich nicht daran. Du
baust RAII-Hüllen und stellst auf Fehlercodes ohne Aufräumcode um, im Zusatz
auf Exceptions.

## Stolpersteine

**Ein Destruktor darf nicht werfen.** Destruktoren sind seit C++11
implizit `noexcept`. Wirft einer während des Stack Unwinding, ruft das
Programm `std::terminate` auf. Ein Destruktor, dessen Freigabe scheitern
kann (`close` liefert einen Fehler), kann den Fehler nur protokollieren.
Wer ihn behandeln will, bietet eine eigene Funktion an, etwa `close()` oder
`commit()`, die einen Fehler melden kann.

**Ein Konstruktor, der wirft, hat keinen Destruktoraufruf.** Das Objekt
existierte nie. Aufgeräumt werden nur die Member und Basisklassen, die
schon fertig konstruiert waren. Deshalb gehört jede Ressource in ein
eigenes Member-Objekt und nicht als roher Zeiger in den Konstruktor.

**Eine Exception, die niemand fängt, räumt womöglich nicht auf.** Ob vor
`std::terminate` der Stack abgebaut wird, ist implementierungsabhängig. In
`main` einen `catch` haben, wenn es auf das Aufräumen ankommt.

**`-fno-exceptions` und die Standardbibliothek.** Mit ausgeschalteten
Exceptions brechen Funktionen, die sonst werfen würden, das Programm ab:
`std::vector::at` außerhalb der Grenzen, `new` ohne Speicher,
`std::optional::value` auf einem leeren `optional`. Wer ohne Exceptions
arbeitet, prüft vorher (`if (opt)`, `size()`) statt hinterher.

**Fehlercodes, die niemand prüft.** Ein Rückgabewert, der verworfen wird,
ist ein verlorener Fehler. `[[nodiscard]]` (C++17) lässt den Compiler
warnen. GCC kennt seit langem `__attribute__((warn_unused_result))`.

**`std::optional` verliert den Grund.** Es sagt nur, dass es nicht ging.
Wer den Grund braucht, gibt ein `struct` aus Fehlercode und Wert zurück
(wie in `a-cleanup-cascade/after`) oder, ab C++23, `std::expected`.

## Diskussionspunkte

**„Bei uns sind Exceptions verboten.“** Dann bleibt der Gewinn trotzdem
derselbe: `a-cleanup-cascade/after` braucht keine Exceptions und hat keinen
Aufräumcode in den Fehlerpfaden. RAII ist von Exceptions unabhängig.

**„Exceptions sind langsam.“** Bei den verbreiteten Implementierungen
(Itanium-ABI bei GCC unter Linux, SEH-basiert bei MSVC unter x64) kostet
der Gutfall nichts oder fast nichts, der geworfene Fall viel, und der Code
wird größer durch die Unwind-Tabellen. Ob das zählt, hängt vom System ab.
Auf Controllern mit wenig Flash ist die Codegröße oft das eigentliche
Argument. Wer es für das eigene System wissen will, misst Codegröße und
Laufzeit mit und ohne `-fno-exceptions`.

**„`goto cleanup` ist doch sauber.“** Ist es, solange es niemand ändert.
`a-cleanup-cascade/before` war korrekt, bis eine Prüfung dazukam. Mit RAII
gibt es diese Art von Änderung nicht mehr, die man falsch machen kann.

**Die Abschlussfrage für den Baustein:** Such in deinem Projekt die
Funktion mit den meisten Fehlerpfaden. Wie viele Zeilen davon sind
Aufräumen?
