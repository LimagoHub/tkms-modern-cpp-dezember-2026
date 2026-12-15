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

Für einen eigenen Ressourcentyp (oder einen `unique_ptr`) heißt das: Es gibt genau zwei Zustände, und der Destruktor muss beide vertragen.

```mermaid
stateDiagram-v2
    [*] --> Besitzt: Konstruktor erwirbt die Ressource
    [*] --> Leer: Default-Konstruktor
    Besitzt --> Leer: als Quelle eines Move
    Leer --> Besitzt: als Ziel eines Move
    Besitzt --> [*]: Destruktor gibt frei
    Leer --> [*]: Destruktor tut nichts
```

„Leer“ ist bei einem eigenen Handle ein definierter Zustand, den du selbst festlegst (zum Beispiel Deskriptor `-1`, Zeiger `nullptr`). Bei Typen der Standardbibliothek wie `std::string` ist der Zustand nach dem Move nur „gültig, aber unbestimmt“. Ausnahme sind die smart pointer: ein `unique_ptr` oder `shared_ptr` ist nach dem Move garantiert leer. Eine Move-Zuweisung an ein Objekt, das schon besitzt, muss die alte Ressource zuerst freigeben. Genau das vergisst `b-sample-buffer/before`.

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

Wo `std::move(a)` in den Wertkategorien (C++11) landet:

```mermaid
flowchart TD
    E["Ausdruck"] --> GL["glvalue<br/>hat Identität"]
    E --> RV["rvalue<br/>darf verschoben werden"]
    GL --> LV["lvalue<br/>a, *p, buf[i]"]
    GL --> XV["xvalue<br/>std::move(a)"]
    RV --> XV
    RV --> PV["prvalue<br/>Probe{}, 42, make_probe()"]
```

`std::move(a)` macht aus dem lvalue `a` ein xvalue: Das Objekt hat weiter eine Identität, darf aber verschoben werden. Ein Move-Konstruktor (`Probe&&`) bindet an rvalues, also an xvalues und prvalues. Ein `const Probe`-xvalue bindet aber nicht an `Probe&&`, nur an `const Probe&`, und damit an den Kopierkonstruktor. Seit C++17 wird aus einem prvalue, der ein Objekt initialisiert, kein temporäres Objekt mehr erzeugt (garantierte copy elision). Für `Probe b = Probe{};` gibt es dann weder Kopie noch Move.

Was ein xvalue ist, in drei Sätzen: Er bezeichnet ein Objekt, das es gibt und das eine Adresse hat, wie ein lvalue. Er darf verschoben werden, wie ein prvalue. Er entsteht durch `std::move(x)` (allgemein `static_cast<T&&>(x)`), durch den Aufruf einer Funktion mit Rückgabetyp `T&&` und durch Memberzugriff auf ein rvalue-Objekt (`std::move(frame).payload`).

Drei Folgen, die im Seminar zählen:

- **`std::move` bewegt nichts.** Es ändert nur die Kategorie des Ausdrucks von lvalue zu xvalue. Bewegt wird erst im Move-Konstruktor, den die Überladungsauflösung deshalb wählt. Das Objekt lebt danach weiter, sein Destruktor läuft später.
- **Was einen Namen hat, ist ein lvalue.** Ein Parameter `Probe&& p` ist im Rumpf ein lvalue. Wer ihn weiterreichen will, schreibt wieder `std::move(p)`, in einem Template mit forwarding reference `std::forward<T>(p)`.
- **`return std::move(local);` ist eine Pessimierung.** Die Kopie darf nur weggelassen werden, wenn `return` den Namen eines lokalen Objekts zurückgibt (NRVO). `std::move(local)` ist ein xvalue und kein Name mehr. GCC warnt mit `-Wpessimizing-move` (in `-Wall`).

Sichtbar machen lässt sich die Kategorie mit `decltype` auf einem geklammerten Ausdruck (C++11), ohne dass das Programm laufen muss:

```cpp
Probe a;
static_assert(std::is_same<decltype((a)), Probe&>::value, "lvalue");
static_assert(std::is_same<decltype((std::move(a))), Probe&&>::value, "xvalue");
static_assert(std::is_same<decltype((Probe{})), Probe>::value, "prvalue");
```

Ohne die zweiten Klammern liefert `decltype(a)` den deklarierten Typ der Variablen und nicht die Kategorie des Ausdrucks.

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

<details>
<summary><b>Auflösung in Bildern</b> (erst nach der Diskussion aufklappen)</summary>

Farbe = Besitzer, rot = Block ohne Besitzer, grau durchgestrichen =
freigegeben. In jedem Block stehen die Werte, oben rechts `g_live`.

**Move-Zuweisung, Ausgangslage:** `a` besitzt Block A mit dem Messwert 1,
`b` besitzt Block B.

![Ausgangslage](b-sample-buffer/img/move-0-ausgangslage.svg)

**before, `b = std::move(a)`:** `b.data_` wird überschrieben, ohne Block B
freizugeben. Block B hat keinen Besitzer mehr (Fehler 1).

![before: Zuweisung](b-sample-buffer/img/move-before-1-zuweisung.svg)

**before, Blockende:** `~b` gibt Block A frei, Block B bleibt übrig.

![before: Blockende](b-sample-buffer/img/move-before-2-blockende.svg)

**after, Teil 1:** Der Parameter `other` entsteht per Move-Konstruktor und
übernimmt Block A.

![after: Parameter](b-sample-buffer/img/move-after-1-parameter.svg)

**after, Teil 2:** `swap(other)` tauscht die Member. `b` besitzt jetzt A,
`other` den alten Block B.

![after: swap](b-sample-buffer/img/move-after-2-swap.svg)

**after, Teil 3:** `~other` gibt Block B frei. Zu keinem Zeitpunkt ist ein
Block ohne Besitzer.

![after: Parameter stirbt](b-sample-buffer/img/move-after-3-parameter-stirbt.svg)

**vector wächst, before:** Move ist nicht `noexcept`, also kopiert `vector`.
Jede Kopie holt einen neuen Block, danach werden die alten freigegeben.

![before: vector kopiert](b-sample-buffer/img/vector-before-kopie.svg)

**vector wächst, after:** Move ist `noexcept`, also verschiebt `vector`.
Die neuen Elemente übernehmen die alten Blöcke, nichts wird kopiert.

![after: vector verschiebt](b-sample-buffer/img/vector-after-move.svg)

</details>

### c-pool-deleter: Ein Deleter mit Zustand wandert mit

Pfad: [`c-pool-deleter/demo`](c-pool-deleter/demo/main.cpp), Pool in [`pool.hpp`](c-pool-deleter/demo/pool.hpp)

Zwei feste Pufferpools `X` und `Y`, ohne Heap. Ein `std::unique_ptr` mit
einem Deleter, der sich seinen Pool merkt, gibt den Puffer an den richtigen
Pool zurück. Das Programm verschiebt, setzt zurück und wandelt in einen
`std::shared_ptr` um.

Frage im Seminar: Erst die Ausgabe der fünf Schritte vorhersagen, dann laufen
lassen. Welcher Pool bekommt am Ende den Puffer, und warum ist das falsch?

<details>
<summary><b>Auflösung Schritt für Schritt</b> (erst nach der Vorhersage aufklappen)</summary>

Speicheraufbau vor Schritt 1: zwei Pools mit je vier Puffern, zwei
`PoolBuffer` mit je zwei Zeigern, alles auf dem Stack.

![Speicheraufbau](c-pool-deleter/img/speicheraufbau.svg)

![Wer zeigt worauf](c-pool-deleter/img/zeiger.svg)

**Schritt 0:** `a` gehört zu `x`, `b` zu `y`. Jeder Deleter kennt seinen Pool.

![Schritt 0](c-pool-deleter/img/schritt-0-ausgangslage.svg)

**Schritt 1 und 2:** `b` gibt seinen alten Puffer an `y` zurück und übernimmt
dann Puffer und Deleter von `a`. Der Deleter des leeren `a` zeigt weiter auf
`x`. `a.reset()` ändert nichts.

![Schritt 1](c-pool-deleter/img/schritt-1-move-zuweisung.svg)

**Schritt 3:** `s` und `t` teilen sich einen Kontrollblock auf dem Heap, in
dem der Deleter liegt.

![Schritt 3](c-pool-deleter/img/schritt-3-shared-ptr.svg)

**Nach dem Block:** Der Puffer ist zurück in `x`. `a` und `b` sind leer, ihre
Deleter zeigen beide auf `x`.

![Nach Schritt 3](c-pool-deleter/img/schritt-3b-nach-dem-block.svg)

**Schritt 4:** `reset` tauscht nur den Pufferzeiger, nie den Deleter. `a`
hält einen Puffer aus `y` und will ihn an `x` zurückgeben.

![Schritt 4](c-pool-deleter/img/schritt-4-reset.svg)

**Schritt 5:** `x` meldet den fremden Puffer, `y` verliert ihn für immer.
Richtig wäre `a = acquire(y);` gewesen.

![Schritt 5](c-pool-deleter/img/schritt-5-ende-main.svg)

</details>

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

## Antworten auf die Fragen im Seminar

*Zum Nachlesen nach dem Baustein. Geprüft mit GCC 13.3, `-std=c++17
-Wall -Wextra -Wpedantic -O2`; nicht geprüft mit MinGW-GCC 13.1 und MSVC.*

### a-move-is-cast

**Frage: Warum wird bei `std::move(c)` kopiert, und warum meldet der
Compiler nichts?**

`std::move(c)` ist `static_cast<const Probe&&>(c)`. Der Move-Konstruktor
nimmt `Probe&&`, und ein `const`-rvalue bindet nicht an eine
nicht-`const` rvalue-Referenz. Der Kopierkonstruktor nimmt `const Probe&`,
und daran bindet jeder Ausdruck vom Typ `const Probe`. Die
Überladungsauflösung findet also eine gültige Funktion, es gibt nichts zu
melden. Aus Sicht des Compilers ist das ein korrektes Programm, nur nicht
das, was der Autor gemeint hat.

Was dazugehört:

- Zeile 1 (`auto&& r = std::move(a);`) zählt nichts. Das ist der Beweis,
  dass `std::move` nichts bewegt. Bewegt wird erst, wenn ein Konstruktor
  oder eine Zuweisung den rvalue annimmt.
- `a.value` ist nach dem Move -1, weil `Probe` das so festlegt. Die Sprache
  schreibt dem verlassenen Objekt keinen Zustand vor.
- Bei `int` gibt es keinen Unterschied zwischen Move und Kopie. Für
  Ganzzahlen, Zeiger und Strukturen daraus ist Move eine Kopie. Das wird
  in b wichtig: Ein roher Zeiger wird beim Move kopiert, nicht genullt.

Wo `const` und `std::move` im echten Code zusammentreffen: Member in einer
`const`-Methode, `const`-Parameter, die „aus Gewohnheit“ `const` sind und
dann in einen Member verschoben werden sollen.

### b-sample-buffer

**Frage: Wo steckt der dritte Fehler?**

In der Kopierzuweisung. Bei `a = a` gibt sie zuerst `data_` frei und
kopiert dann aus `o.data_`, das derselbe, jetzt freigegebene Speicher ist.
Das ist undefined behavior. Ein `if (this != &o)` repariert die
Selbstzuweisung, aber nicht den zweiten Mangel: Wirft `new` in `init_from`,
ist `data_` schon freigegeben und das Objekt hält einen hängenden Zeiger,
dessen Destruktor später noch einmal `delete[]` aufruft. Copy-and-swap löst
beides, weil erst kopiert und dann getauscht wird.

Bewusst nicht in `main` gezeigt, weil es undefined behavior wäre und die
Ausgabe nichts beweisen würde. Wenn du es sehen willst: `a = a;` einfügen
und mit `-fsanitize=address` bauen (nur mit GCC unter Linux geprüft; MinGW
bringt keinen AddressSanitizer mit, MSVC hat `/fsanitize=address`, nicht
ausprobiert).

**Frage: Warum kopiert der `vector`, obwohl es einen Move-Konstruktor gibt?**

Beim Wachsen muss `std::vector` die alten Elemente in den neuen Speicher
bringen. Wirft dabei ein Move, sind die bereits verschobenen Elemente im
alten Speicher verlassen und der `vector` kann seinen alten Zustand nicht
wiederherstellen. Der Standard verlangt für `push_back` und `emplace_back`
aber genau das (strong exception guarantee). Deshalb nimmt die Bibliothek
über `std::move_if_noexcept` den Move nur, wenn er `noexcept` ist oder wenn
es keinen Kopierkonstruktor gibt. In `before` gibt es eine Kopie, und der
Move ist nicht `noexcept`: kopiert.

Die 7 Kopien: Kapazität 1, 2, 4, 8 bei GCC, also beim 2., 3. und 5. Element
umziehen, 1 + 2 + 4 = 7. Bei MSVC wächst der `vector` um den Faktor 1,5,
die Zahl ist dort eine andere (nicht nachgemessen).

Mit `-fno-exceptions` bleibt es bei 7 Kopien (geprüft, GCC 13.3).
`noexcept` ist eine Eigenschaft des Typs, die die Bibliothek zur
Compilezeit abfragt, kein Laufzeitmechanismus.

**Nachfrage: Reicht es, den Move-Konstruktor mit `noexcept` zu
deklarieren?**

Ja. In `before` genügt `SampleBuffer(SampleBuffer&& o) noexcept`, und aus 7
Kopien werden 7 Moves (geprüft mit einem Minimalbeispiel, GCC 13.3, C++11
und C++17). Die Move-Zuweisung bleibt dabei kaputt (Fehler 1), das ist ein
anderes Thema. Der Mechanismus in vier Schritten:

1. Was beim Wachsen passiert. `emplace_back` auf einen vollen `vector`
   (Kapazität 4, fünftes Element): neuen Puffer holen, Elemente 0..3 aus dem
   alten in den neuen Puffer bringen, das neue Element anlegen, die alten
   Elemente zerstören und den alten Puffer freigeben. Schiefgehen kann es
   beim Umziehen der Elemente.
2. Warum Kopieren sicher ist und Move nicht. Wirft die Kopie bei Element 2,
   sind die Elemente im alten Puffer unberührt. Der `vector` zerstört die
   fertigen Kopien 0 und 1, gibt den neuen Puffer frei und wirft weiter;
   alles ist wie vorher. Wirft dagegen der Move bei Element 2, sind die
   Elemente 0 und 1 im alten Puffer schon ausgeräumt (moved-from). Sie
   zurückzuschieben hieße wieder zu moven, und das könnte wieder werfen. Der
   alte Zustand ist nicht sicher herstellbar.
3. Was der Standard verlangt. Für das Einfügen eines einzelnen Elements am
   Ende (`push_back`, `emplace_back`) gilt: Wirft etwas, hat der Aufruf
   keine Wirkung, sofern `T` kopierbar ist oder der Move nicht wirft. Nur
   für einen nicht kopierbaren Typ mit werfendem Move ist der Zustand danach
   unspezifiziert. Dasselbe Muster gilt für `reserve` und das Umziehen bei
   `resize`.
4. Die Entscheidung fällt zur Compilezeit. `std::move_if_noexcept(x)`
   (C++11, `<utility>`) liefert `const T&`, also Kopie, wenn
   `!std::is_nothrow_move_constructible<T>::value &&
   std::is_copy_constructible<T>::value`; sonst `T&&`, also Move. libstdc++
   und die MSVC-STL machen intern dieselbe Abfrage. Der Compiler sieht nur
   die Deklaration, er prüft nicht, ob der Rumpf wirklich nicht wirft.
   `noexcept` ist ein Versprechen im Typ.

Übersicht (gemessen mit 5 × `emplace_back`, GCC 13.3):

| Typ | kopierbar | Move `noexcept` | Ergebnis beim Wachsen | Garantie |
|---|---|---|---|---|
| `before` | ja | nein | 7 Kopien | strong |
| `before` + `noexcept` | ja | ja | 7 Moves | strong |
| nicht kopierbar, Move ohne `noexcept` | nein | nein | 7 Moves | keine strong |
| eigener Destruktor, sonst nichts | ja | (kein Move) | 7 Kopien | strong |
| Rule of Zero, Member mit `noexcept`-Move | ja | ja (implizit) | 7 Moves | strong |

Was man dazu wissen muss:

- Es zählt nur der Move-**Konstruktor**. Die Move-Zuweisung spielt beim
  Umziehen keine Rolle, wohl aber bei `insert` und `erase` in der Mitte,
  wo die Bibliothek ohnehin nur die basic guarantee gibt.
- Wirft eine `noexcept`-Funktion trotzdem, wird `std::terminate`
  aufgerufen. Das ist kein undefined behavior, aber auch kein Weiterwerfen
  (ob vorher der Stack abgebaut wird, ist implementation-defined). Also nur
  versprechen, was stimmt. Ein Move, der nur Zeiger, Handles und Größen
  umhängt, wirft praktisch nie.
- Der implizite oder mit `= default` erklärte Move-Konstruktor ist
  automatisch `noexcept`, wenn die Move-Konstruktoren aller Basen und
  Member es sind. Rule of Zero liefert das gratis; prüfen lässt es sich mit
  `static_assert(std::is_nothrow_move_constructible<T>::value, "")`
  (`_v`-Form ab C++17).
- In Templates, wo `T` unbekannt ist: bedingtes
  `noexcept(std::is_nothrow_move_constructible<T>::value)` (C++11).
- Bei `-fno-exceptions` ändert sich an den Type Traits nichts (siehe oben:
  weiter 7 Kopien). Auch in Projekten ohne Exceptions also `noexcept`
  schreiben, sonst bezahlst du die Kopien, ohne je davon zu profitieren.

Fallstricke:

- Ein selbst deklarierter Destruktor (oder Kopierkonstruktor bzw.
  Kopierzuweisung) unterdrückt den impliziten Move. Der `vector` kopiert
  dann immer, still und ohne Warnung. Das ist der häufigste Fall in alten
  Codebasen: ein leerer `~Device() {}` „zur Sicherheit“. Gemessen: 7 Kopien,
  `is_nothrow_move_constructible` ist `false`, obwohl der Member einen
  `noexcept`-Move hat.
- Ist der Typ nicht kopierbar (`unique_ptr`-Member, gelöschter
  Kopierkonstruktor) und der Move nicht `noexcept`, wird trotzdem gemovt.
  Du verlierst die strong guarantee, ohne es zu merken. Das ist der Fall
  aus der Übung (Zusatz „`noexcept` wieder wegnehmen“).
- Wird der Move-Konstruktor außerhalb der Klasse definiert, muss `noexcept`
  an Deklaration und Definition stehen; eine Abweichung ist ein
  Compilefehler.
- Ältere MSVC-Versionen vor VS 2015 kennen `noexcept` nicht (nur
  `throw()`). Nicht nachgeprüft; wenn du einen älteren MSVC im Einsatz
  hast, dort klären.

Merksatz: *Der `vector` moved nur, wenn du ihm im Typ versprichst, dass der
Move nicht wirft.*

**Fehler 1, Move-Zuweisung:** übernimmt die Felder und vergisst den eigenen
Speicher. Ausgabe „1 Bloecke offen“.

Was `after` zeigt:

- `std::exchange(o.data_, nullptr)` (C++14): liefert den alten Wert und
  setzt den neuen, in einem Ausdruck. Unter C++11 von Hand: erst kopieren,
  dann nullen.
- Die Zuweisung mit Parameter per Wert: Bei `b = a` wird der Parameter
  kopiert, bei `b = std::move(a)` verschoben. Der alte Inhalt von `b` landet
  im Parameter und stirbt mit ihm. Selbstzuweisung ist kein Sonderfall.
- Kosten: Copy-and-swap verschenkt die Möglichkeit, vorhandenen Speicher
  wiederzuverwenden, wenn die Kapazität reicht. Für einen Puffer, der oft
  gleich groß zugewiesen wird, kann eine eigene Kopierzuweisung schneller
  sein. Erst messen.
- Die `static_assert`-Zeile ist der eigentliche Gewinn: Wer später den
  Move-Konstruktor ändert und `noexcept` verliert, bekommt einen
  Compilefehler statt einer stillen Kopie.

Rule of Zero als Ausblick: Mit `std::vector<int>` statt `int*` schreibt
`SampleBuffer` keine einzige der fünf Funktionen, und alle sind richtig. In
Projekten ohne Heap: `std::array` plus Größe, ebenfalls Rule of Zero.

### c-pool-deleter

**Frage: Was gibt das Programm in den fünf Schritten aus? Welcher Pool
bekommt am Ende den Puffer, und warum ist das falsch?**

Tatsächliche Ausgabe:

```text
1: b = std::move(a)
  Y: Puffer 0 zurueck
2: a.reset()
3: shared_ptr
  use_count = 2, b leer: 1
  X: Puffer 0 zurueck
4: a.reset(y.take())
5: Ende main
  X: FEHLER, fremder Puffer
```

Erläuterung je Schritt:

1. **`b = std::move(a)`.** Der alte Puffer von `b` stammt aus `y` und geht
   nach `y` zurück, also richtig. Der Standard beschreibt die
   Move-Zuweisung als `reset(u.release())`, danach
   `get_deleter() = std::forward<D>(u.get_deleter())`. Der alte Puffer wird
   also noch mit dem alten Deleter von `b` freigegeben, erst danach
   übernimmt `b` den Deleter von `a`. Jetzt hält `b` den Puffer aus `x` und
   einen Deleter auf `x`.
2. **`a.reset()`.** Keine Ausgabe. `a` ist nach dem Move leer
   (`a.get() == nullptr`), und `reset()` auf einem leeren `unique_ptr` ruft
   den Deleter nicht auf. Einen Deleter hat `a` trotzdem weiterhin: Er ist
   ein Member und wird beim Move nicht entfernt. Für `PoolDeleter` war der
   Move eine Kopie des Zeigers, `a.get_deleter().pool` zeigt also weiter
   auf `x`. Das wird in Schritt 4 wichtig.
3. **`shared_ptr`.** Bei der Umwandlung wandert `PoolDeleter` in den
   Kontrollblock des `shared_ptr`. Im Typ steht er nicht mehr,
   `shared_ptr<Buffer>` sieht mit jedem Deleter gleich aus (type erasure).
   `t = s` kopiert den Deleter nicht, beide teilen denselben Kontrollblock:
   ein Kontrollblock, zwei Besitzer, ein Deleter. Er läuft genau einmal, am
   Ende des Blocks, wenn `t` und `s` beide weg sind, und gibt den Puffer
   nach `x` zurück. `b` ist nach der Umwandlung leer.
4. **`a.reset(y.take())`.** Keine Ausgabe, denn `a` war leer, es gibt
   nichts freizugeben. Aber: `a` hält jetzt einen Puffer aus `y` mit dem
   Deleter, der noch auf `x` zeigt. `reset` tauscht nur den Zeiger, nie den
   Deleter.
5. **Ende `main`.** `a` wird zerstört und gibt den Puffer an `x`. Das ist
   der falsche Pool. Ohne die Prüfung in `give_back` wäre das undefined
   behavior. Pool `y` behält den Puffer als belegt, ein Leck im Pool.

Richtig wäre in Schritt 4 `a = acquire(y);`. Dann kommen Zeiger und
Deleter zusammen, und die Move-Zuweisung sorgt für beides.

Was man dazu wissen muss:

- **`reset` tauscht den Zeiger, nicht den Deleter.** `p.reset(q)` gibt den
  alten Zeiger mit dem vorhandenen Deleter frei und übernimmt `q`, behält
  aber den Deleter. Kommt `q` aus einer anderen Quelle, passt der Deleter
  nicht mehr zum Zeiger. Das gilt immer, nicht nur nach einem Move. Nach
  einem Move fällt es nur weniger auf, weil man den ausgeräumten Zeiger für
  „neu“ hält.
- **Versteckte Allokation.** Die Umwandlung in `shared_ptr` in Schritt 3
  legt den Kontrollblock dynamisch an, und für den Konstruktor aus
  `unique_ptr` gibt es keine Variante mit Allokator. Der Pool war
  eingeführt worden, um den Heap zu vermeiden; diese Zeile holt ihn zurück,
  ohne dass man es ihr ansieht.
- **Der Deleter eines `shared_ptr` läuft im Thread, der die letzte
  Referenz aufgibt.** Ist `give_back` nicht threadsicher, ist das ein Thema
  für Baustein 09.
- **Warum der Deleter überhaupt Zustand hat.** In C heißt dieselbe
  Freigabe `pool_give(pool, buf)`, und dass `buf` zu genau diesem `pool`
  gehört, ist Konvention. Mit `PoolDeleter` steht die Zuordnung im Objekt,
  das den Puffer besitzt. Gibt es nur einen Pool, gehört der Bezug in den
  Deleter-*Typ* (ohne Zustand), und `unique_ptr` bleibt so groß wie ein
  Zeiger.

Merksatz: *Zeiger und Deleter gehören zusammen. Wer nur den Zeiger
austauscht, behält den alten Deleter.*
