# 03-move

## Worum es geht

Baustein 02 hat Werte zurückgegeben und in Objekten gehalten. Das geht bei
Daten. Bei Ressourcen geht es im klassischen C++ nicht: Ein Dateihandle, ein
Geräte-Deskriptor oder ein Puffer aus einem Pool darf nicht kopiert werden,
weil sonst zwei Objekte dieselbe Ressource freigeben. Also wird der Typ
nicht kopierbar gemacht, und ab da wandert er als Zeiger durchs Programm.
Wem er gehört, steht wieder im Kommentar.

Move (C++11) ist die fehlende Operation: Der Besitz geht von einem Objekt
auf ein anderes über, ohne dass die Ressource verdoppelt wird. Danach kann
ein Typ, der nicht kopierbar ist, trotzdem zurückgegeben, in einen
`std::vector` gestellt und an eine Funktion übergeben werden, die ihn
behält.

## Die Denkumstellung

Die alte Frage lautet: *Kopierbar oder nicht?* Nicht kopierbar heißt
unbeweglich, und Unbewegliches wird über Adressen angesprochen.

Die neue Frage lautet: *Darf der Besitz weitergegeben werden?* Wenn ja, ist
der Typ verschiebbar. Kopierbar ist er nur, wenn es eine sinnvolle Kopie der
Ressource gibt.

Drei Dinge gehören dazu:

- **`std::move` bewegt nichts.** Es ist ein Cast auf einen rvalue (genauer:
  xvalue). Was danach passiert, entscheidet der Typ: Hat er einen
  Move-Konstruktor, wird verschoben, sonst kopiert.
- **Das verlassene Objekt lebt weiter.** Sein Destruktor läuft trotzdem. Es
  muss deshalb in einem Zustand sein, den der Destruktor verträgt und dem man
  einen neuen Wert zuweisen kann. Mehr verspricht die Standardbibliothek für
  ihre eigenen Typen nicht („gültig, aber unbestimmt“).
- **Move muss `noexcept` sein.** Sonst kopiert `std::vector` beim Wachsen,
  sobald der Typ kopierbar ist, weil es nur so seine Zusage einhalten kann,
  bei einer Exception den alten Zustand zu behalten.

## Beispiele

Jedes Beispiel ist ein eigenständiges Teilprojekt.

### a-move-is-cast: std::move ist ein Cast

Pfad: [`a-move-is-cast/demo`](a-move-is-cast/demo/main.cpp)

Ein Typ `Probe` zählt Kopien und Moves. Gezählt wird nach
`auto&& r = std::move(a);`, nach `Probe b = std::move(a);` und nach
`std::move` auf ein `const`-Objekt. Dazu ein `int`, das „verschoben“ wird.

```text
auto&& r = std::move(a);           Kopien=0 Moves=0
Probe b = std::move(a);            Kopien=0 Moves=1
  a.value nach dem Move: -1
const Probe c = b;                 Kopien=1 Moves=0
Probe d = std::move(c);  // const! Kopien=1 Moves=0
  int: n=7 m=7
```

Frage im Seminar: Warum wird bei `std::move(c)` kopiert, und warum meldet
der Compiler nichts?

### b-sample-buffer: Rule of Five, einmal falsch und einmal richtig

Pfad: [`b-sample-buffer/before`](b-sample-buffer/before/main.cpp), [`b-sample-buffer/after`](b-sample-buffer/after/main.cpp)

Ein Messpuffer verwaltet ein `int`-Array mit `new[]`/`delete[]` und schreibt
alle fünf Sonderfunktionen selbst. `before` hat drei Fehler. Zwei davon
zeigt die Ausgabe:

```text
nach Move-Zuweisung: 1 Bloecke offen
vector mit 5 Puffern: 7 Kopien beim Wachsen
```

Der dritte steht in der Kopierzuweisung und zeigt sich nur bei `a = a`.

`after` macht den Move-Konstruktor `noexcept` und schreibt ihn mit
`std::exchange` (C++14). Eine einzige Zuweisung mit Parameter per Wert
(copy-and-swap) deckt Kopie und Move ab. Ausgabe: 0 Blöcke offen, 0 Kopien.

Fragen im Seminar: Wo steckt der dritte Fehler? Warum kopiert der `vector`,
obwohl es einen Move-Konstruktor gibt?

### c-pool-deleter: Ein Deleter mit Zustand wandert mit

Pfad: [`c-pool-deleter/demo`](c-pool-deleter/demo/main.cpp), Pool in [`pool.hpp`](c-pool-deleter/demo/pool.hpp)

Zwei feste Pufferpools `X` und `Y`, ohne Heap. Ein `std::unique_ptr` mit
einem Deleter, der sich seinen Pool merkt, gibt den Puffer an den richtigen
Pool zurück. Das Programm verschiebt, setzt zurück und wandelt in einen
`std::shared_ptr` um.

Frage im Seminar: Erst die Ausgabe der fünf Schritte vorhersagen, dann laufen
lassen. Welcher Pool bekommt am Ende den Puffer, und warum ist das falsch?

## Übung

Pfad: [`exercises/03-move`](../../exercises/03-move/). Aufgabenstellung in
[`task.md`](../../exercises/03-move/task.md), Startpunkt in
[`start/`](../../exercises/03-move/start/main.cpp).

Ein Geräte-Handle im C++98-Stil ist nicht kopierbar und wandert deshalb als
Zeiger durchs Programm. Ein Deskriptor bleibt offen. Du machst das Handle
verschiebbar und stellst das Programm auf Werte um, ohne `new` und `delete`.

## Stolpersteine

**`std::move` auf `const` kopiert still.** `std::move(c)` liefert
`const Probe&&`. Das passt nicht auf `Probe&&`, wohl aber auf
`const Probe&`, also wird der Kopierkonstruktor genommen. Kein Fehler, keine
Warnung bei GCC 13 und MSVC. clang-tidy hat dafür
`performance-move-const-arg` (nicht geprüft, Clang ist hier nicht im
Einsatz).

**Nicht `return std::move(x);`.** Bei einem lokalen Objekt verhindert das
die Weglassung der Kopie (NRVO) und erzwingt einen Move. GCC warnt mit
`-Wpessimizing-move` (in `-Wall` enthalten). `return x;` verschiebt
ohnehin, wenn nicht weggelassen wird.

**Nach dem Move nicht mehr lesen.** Ein verlassenes Objekt darf zerstört und
neu zugewiesen werden. Was es sonst enthält, hängt vom Typ ab: Ein
verlassener `std::unique_ptr` ist garantiert leer, ein verlassener
`std::string` oder `std::vector` ist gültig, aber unbestimmt.

**Ein selbst geschriebener Destruktor schaltet Move ab.** Wer den Destruktor,
den Kopierkonstruktor oder die Kopierzuweisung deklariert, bekommt keine
implizit erzeugten Move-Operationen. Der Typ wird dann still kopiert, wo
man einen Move erwartet. Das ist der häufigste Grund für „Move bringt bei
uns nichts“.

**Move-Zuweisung muss den eigenen Besitz freigeben.** Wer nur die Felder
übernimmt, verliert die Ressource, die das Ziel vorher hatte. Das ist
Fehler 1 in `b-sample-buffer/before`.

**Der Deleter wird mitverschoben.** Bei `b = std::move(a)` übernimmt `b`
auch den Deleter von `a`, mit dessen Zustand. In `c-pool-deleter` zeigt `a`
danach noch auf Pool `X` und gibt in Schritt 4 einen Puffer von `Y` an `X`
zurück. Ausführlich in der Trainerfassung.

## Diskussionspunkte

**„Move ist doch nur eine Optimierung.“** Für Daten ja: Ein `std::vector`
wird verschoben statt kopiert, und das spart Zeit. Für Ressourcen ist es
mehr: Ohne Move kann ein nicht kopierbarer Typ nicht zurückgegeben, nicht in
Containern gehalten und nicht übergeben werden. Move macht Besitz zu etwas,
das man weitergeben kann.

**„Bei uns gibt es keine Exceptions, wozu dann `noexcept`?“** Weil die
Standardbibliothek es abfragt, unabhängig davon, ob Exceptions eingeschaltet
sind. Ohne `noexcept` kopiert `std::vector` beim Wachsen. Mit
`-fno-exceptions` ändert sich daran nichts, die Abfrage ist eine
Compilezeit-Eigenschaft des Typs. (Geprüft mit libstdc++ von GCC 13; MSVC
STL verhält sich laut Standard genauso, nicht nachgemessen.)

**„Rule of Five ist viel Code.“** Stimmt, und deshalb ist das Ziel Rule of
Zero: Nur eine kleine Klasse pro Ressource schreibt die fünf Funktionen,
alle anderen bestehen aus solchen Klassen und schreiben keine. In der Übung
ist `DeviceHandle` die eine Klasse, und `Bus` schreibt nichts mehr.

**Die Abschlussfrage für den Baustein:** Such in deinem Projekt eine Klasse
mit privatem, nicht implementiertem Kopierkonstruktor. Wie wird sie
herumgereicht, und wem gehört sie dabei?
