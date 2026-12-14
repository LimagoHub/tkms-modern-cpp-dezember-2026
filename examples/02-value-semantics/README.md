# 02-value-semantics

## Worum es geht

Ein Wert ist ein Objekt, das seine Daten selbst enthält, statt auf fremde
Daten zu zeigen. Die Daten entstehen und vergehen mit dem Objekt, und kein
anderes Objekt teilt sie. Wer einen Wert hat, muss deshalb nicht fragen,
wem die Daten gehören, wie lange sie gültig sind und wer sie sonst noch
verändert. Sie gehören dem Wert, sie leben so lange wie er, und außer ihm
verändert sie niemand.

Im klassischen C++ werden Ergebnisse oft über Zeiger hinausgereicht
(Out-Parameter), und Objekte merken sich Adressen fremder Daten statt der
Daten selbst. Beides spart scheinbar Kopien. Es verschiebt aber
Verantwortung zum Aufrufer: Er muss Speicher bereitstellen, ihn richtig
vorbelegen, darf ihn nicht gleichzeitig als Eingabe benutzen und muss
dafür sorgen, dass die Daten hinter der Adresse lange genug leben. Nichts
davon steht in der Signatur.

Baustein 01 hat gezeigt, dass der Besitzer einer Ressource ein Objekt sein
soll. Baustein 02 zieht die Folgerung für Daten: Das Objekt, das Daten
besitzt, ist ein Wert, und Werte werden zurückgegeben und kopiert, nicht
über Adressen geteilt.

## Die Denkumstellung

Die alte Frage lautet: *Wie vermeide ich die Kopie?* Die Antwort ist ein
Zeiger, und mit ihm kommen die Fragen nach Vorbelegung, Aliasing und
Lebensdauer.

Die neue Frage lautet: *Wem gehören die Daten?* Gehören sie dem Ergebnis,
wird das Ergebnis per Wert zurückgegeben. Gehören sie dem Objekt, enthält
das Objekt sie per Wert.

Drei Verschiebungen gehören dazu:

- **Rückgabe statt Out-Parameter.** Die Funktion legt das Ergebnis selbst an
  und belegt es vollständig. Der Aufrufer kann es `const` machen.
- **Daten statt Adressen in Objekten.** Ein Objekt, das sich nur eine Adresse
  merkt, teilt seine Daten mit jemandem, den es nicht kennt.
- **Kopien zählen statt vermuten.** Bei der Rückgabe per Wert wird das
  Ergebnis meist direkt im Speicher des Aufrufers angelegt, ohne Kopie. Für
  `return T{...};` garantiert das C++17, für `return t;` darf der Compiler
  es tun, muss aber nicht. Wird doch kopiert, sind es bei kleinen Objekten
  ein paar Bytes. Ein Out-Parameter ist dafür nicht gratis: Das Objekt muss
  beim Aufrufer im Speicher liegen, und weil der Compiler nicht weiß, ob der
  Zeiger auf die Eingabe zeigt, muss er jeden Schreibzugriff sofort
  ausführen. Rückgabe per Wert ist deshalb praktisch nie teurer.

## Beispiele

Jedes Beispiel ist ein eigenständiges Teilprojekt.

### a-out-param: Statistik über Messblöcke

Pfad: [`a-out-param/before`](a-out-param/before/main.cpp), [`a-out-param/after`](a-out-param/after/main.cpp)

`compute_stats` schreibt Minimum, Maximum, Summe und Anzahl in einen
Out-Parameter, im C++98-Stil als Referenz. `Stats` belegt sich im
Konstruktor vor, aber nur einmal, und `compute_stats` verlässt sich darauf,
dass das Objekt frisch ist. Beim ersten Block stimmt
das. Beim zweiten Block wird dieselbe Variable wiederverwendet, und das
Ergebnis mischt beide Blöcke: `min=11 mittel=17` statt `min=20 mittel=21`.

In `after` gibt `compute_stats` ein `Stats` zurück und belegt es selbst vor.
Der Aufrufer bekommt zwei `const`-Werte.

```cpp
const Stats s2 = compute_stats(block2, 4);
```

Frage im Seminar: Wo steht in `before`, wie `s` vor dem Aufruf aussehen muss?

### b-shared-buffer: Frames aus einem Empfangspuffer

Pfad: [`b-shared-buffer/before`](b-shared-buffer/before/main.cpp), [`b-shared-buffer/after`](b-shared-buffer/after/main.cpp)

Drei Nachrichten kommen nacheinander im selben Empfangspuffer an und werden
in eine Warteschlange gestellt. In `before` merkt sich ein `Frame` nur die
Adresse des Puffers. Am Ende zeigen alle drei Frames auf die letzte
Nachricht: dreimal `MSG 2`.

In `after` enthält ein `Frame` ein `std::array<char, 32>` (C++11). Das
Anlegen kopiert die Daten, 40 Bytes pro Frame. Dafür gehört jedem Frame
seine Nachricht, so lange er lebt.

```mermaid
flowchart TB
    subgraph vorher["before: Frame merkt sich nur die Adresse"]
        direction LR
        q0["queue[0]<br/>Zeiger + Länge"] --> rx["rx_buf<br/>enthält zuletzt MSG 2"]
        q1["queue[1]<br/>Zeiger + Länge"] --> rx
        q2["queue[2]<br/>Zeiger + Länge"] --> rx
    end
    subgraph nachher["after: Frame enthält seine Daten"]
        direction LR
        rx2["rx_buf<br/>wird überschrieben"] -. "kopiert beim Anlegen" .-> p0["queue[0]<br/>MSG 0"]
        rx2 -.-> p1["queue[1]<br/>MSG 1"]
        rx2 -.-> p2["queue[2]<br/>MSG 2"]
    end
    vorher ~~~ nachher
```

Oben hängt die Lebensdauer jedes Frames an `rx_buf`, ohne dass der Typ `Frame` das verrät. Unten hängt sie an nichts mehr außer am Frame selbst.

Frage im Seminar: Was passiert in `before`, wenn die Warteschlange länger
lebt als der Empfangspuffer?

### c-copy-count: Wie oft wird wirklich kopiert?

Pfad: [`c-copy-count/demo`](c-copy-count/demo/main.cpp)

Ein Typ `Probe` mit 256 Bytes Nutzlast zählt jede Kopie. Gezählt wird bei
Rückgabe eines unbenannten Objekts, eines benannten Objekts, Übergabe per
Wert, Übergabe per `const&` und Zuweisung. Normal gebaut wird nur bei der
Übergabe per Wert kopiert und bei der Zuweisung zugewiesen. Mit
`-fno-elide-constructors` (nur GCC) sieht man, welche Kopien der Compiler
sonst einspart und welche der Standard seit C++17 verbietet.

Frage im Seminar: Wie viele Kopien erwartest du bei `Probe b = make_named();`?

## Übung

Pfad: [`exercises/02-value-semantics`](../../exercises/02-value-semantics/). Aufgabenstellung in
[`task.md`](../../exercises/02-value-semantics/task.md), Startpunkt in
[`start/`](../../exercises/02-value-semantics/start/main.cpp).

Eine Kanalkonfiguration wird über zwei Funktionen mit Out-Parametern
aufgebaut. Zwei der Ausgaben sind falsch. Du findest die Ursachen durch
Lesen und stellst dann auf Rückgabe per Wert um.

## Stolpersteine

**Rückgabe per Wert ist nicht automatisch kopierfrei.** Zwei Fälle sind zu
unterscheiden, und für beide gibt es eingeführte Namen:

- **RVO** (Return Value Optimization): Zurückgegeben wird ein unbenanntes
  Objekt, `return Stats{...};`. Seit C++17 ist das keine Optimierung mehr,
  sondern vorgeschrieben (garantierte copy elision). Das Objekt wird direkt
  im Speicher des Aufrufers angelegt, ein Zwischenobjekt gibt es nicht.
- **NRVO** (Named Return Value Optimization): Zurückgegeben wird ein
  benanntes lokales Objekt, `Stats s; ...; return s;`. Der Compiler darf `s`
  von vornherein im Speicher des Aufrufers anlegen, dann entfällt die Kopie
  beim `return`. Erlaubt ist das seit C++98, garantiert bis heute nicht. GCC
  und MSVC tun es bei eingeschalteter Optimierung in einfachen Fällen. Es
  scheitert typischerweise, wenn verschiedene Pfade verschiedene Objekte
  zurückgeben (`if (x) return a; return b;`).

Wird nicht weggelassen, wird seit C++11 verschoben statt kopiert, wenn der
Typ das kann. Das ist Baustein 03.

**Große Werte brauchen Stack.** Ein Ergebnis von 4 KB per Wert liegt auf dem
Stack des Aufrufers. Mit kleinen Task-Stacks auf einem Controller ist das
eine echte Grenze, unabhängig davon, ob kopiert wird.

**Übergabe per Wert kopiert wirklich.** Für Eingaben, die nur gelesen werden,
ist `const T&` richtig, sobald `T` größer als zwei, drei Maschinenworte ist.
Für kleine Typen wie `Range` ist die Übergabe per Wert genauso gut oder
besser.

**Nie eine Referenz auf ein lokales Objekt zurückgeben.** `const Stats&
compute_stats(...)` mit `return s;` gibt eine Referenz auf ein Objekt
zurück, das beim Verlassen der Funktion zerstört wird. Das ist undefined
behavior. GCC warnt mit `-Wreturn-local-addr` (Standard an), MSVC mit
C4172.

**`const` gehört an die Variable, nicht an den Rückgabetyp.** Die Regel
`const Stats f();` stammt aus C++98 und sollte Unsinn wie `f() = x;`
verhindern. Ab C++11 hat sie eine Nebenwirkung: Ein `const`-Ergebnis kann
nicht verschoben werden, nur kopiert. Bei `Stats` merkt man davon nichts,
weil ein `struct` aus `int`s beim Verschieben ohnehin kopiert wird, und
`const Stats s = f();` legt das Ergebnis seit C++17 direkt in `s` an, ganz
ohne Kopie. Spürbar wird es, sobald der Typ Ressourcen hält und das
Ergebnis einer vorhandenen Variablen zugewiesen wird:

```cpp
auto read_block() -> const std::vector<int>;
v = read_block();          // Kopie aller Elemente statt Move

auto acquire() -> const std::unique_ptr<Buffer>;
p = acquire();             // Compilefehler: unique_ptr ist nicht kopierbar
```

Wer das Ergebnis unveränderlich haben will, schreibt `const` an die
eigene Variable: `const Stats s = compute_stats(...);`. Das kostet nichts
und verbaut nichts. Warum verschieben bei Ressourcen etwas anderes ist als
kopieren, zeigt Baustein 03.

**Kopierte Zeiger sind keine kopierten Daten.** Ein Objekt mit einem
Zeiger-Member wird beim Kopieren flach kopiert: Beide Kopien zeigen auf
dieselben Daten. Genau das passiert in `b-shared-buffer/before`, nur ohne
dass jemand eine Kopie hingeschrieben hätte.

## Diskussionspunkte

**„Kopieren ist teuer, deshalb überall Zeiger.“** Nachzählen statt
behaupten: `c-copy-count` zeigt, dass bei der Rückgabe in der Regel gar
nicht kopiert wird. Wo kopiert wird, sind es bei `Frame` 40 Bytes, das ist
ein Bruchteil eines Cache-Misses. Teuer ist der Fehler in `b-shared-buffer`.

**„Out-Parameter sind bei uns Konvention.“** Viele C-APIs liefern über
Out-Parameter, und das bleibt so. Die Frage ist, ob eigener neuer Code das
auch muss. Eine dünne Hülle um die C-Funktion, die einen Wert zurückgibt,
kostet eine Zeile.

**„Und wie melde ich dann einen Fehler?“** Berechtigte Frage, wenn der
Rückgabewert bisher der Fehlercode war. Das ist Baustein 05. Bis dahin:
Funktionen, die nicht scheitern können, gibt es mehr, als man denkt.

**Die Abschlussfrage für den Baustein:** Such in deinem Projekt eine
Funktion mit Out-Parameter. Was muss der Aufrufer vor dem Aufruf tun, und
wo steht das?
