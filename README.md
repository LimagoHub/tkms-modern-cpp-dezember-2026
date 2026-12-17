# tkms-modern-cpp-dezember-2026

Seminar „Modernes C++" (C++11/14/17)

## Zweck

Dieses Repository enthält Beispiele, Übungen und das durchgehende Skript für ein mehrtägiges Firmenseminar. Es ist kein Produktivprojekt.

Das Seminar richtet sich an erfahrene Entwickler, die aus C bzw. klassischem C++98 kommen. Es ist eine Denkschulung, keine Syntaxschulung: Konzepte zuerst, Syntax dort, wo sie gebraucht wird.

Der rote Faden:

> Im klassischen C++ sind Lebensdauer und Eigentümerschaft Konvention,
> Kommentar und Disziplin. In modernem C++ sind sie Teil des Typsystems.

## Inhalt

1. [01 ownership-raii](#01-ownership-raii)
2. [02 value-semantics](#02-value-semantics)
3. [03 move](#03-move)
4. [04 types-invariants](#04-types-invariants)
5. [05 error-handling](#05-error-handling)
6. [06 compile-time](#06-compile-time)
7. [07 expressing-intent](#07-expressing-intent)
8. [08 undefined-behavior](#08-undefined-behavior)
9. [09 concurrency-overview](#09-concurrency-overview)
10. [10 cpp17-delta](#10-cpp17-delta)
11. [Anhang](#anhang)

## Wie dieses Repo benutzt wird

### Aufbau

Zu jedem Baustein gibt es `examples/NN-name/` und `exercises/NN-name/`. Darin liegen die Teilprojekte:

| Verzeichnis | Inhalt |
|---|---|
| `examples/NN-name/before/` | Ausgangscode im klassischen Stil (C++98, an der Hardwaregrenze C), absichtlich schlecht |
| `examples/NN-name/after/` | Moderne Fassung |
| `exercises/NN-name/start/` | Startpunkt für die Teilnehmer |

### In CLion öffnen

Jedes Teilprojekt wird **einzeln** geöffnet: *File → Open* und dann das Verzeichnis `before/`, `after/`, `start/` oder `solution/` wählen, nicht die Repo-Wurzel. Es gibt keine Wurzel-`CMakeLists.txt`. Jedes Teilprojekt bringt `CMakeLists.txt` und `CMakePresets.json` mit und ist ein eigenes, baubares und lauffähiges Target.

### Presets

| Preset | Wofür |
|---|---|
| `mingw-debug` | Referenz: MinGW-w64 GCC 13.1. Normaler Arbeitsmodus. |
| `mingw-release` | Referenz mit Optimierung, zum Vergleich von Debug und Release. |
| `msvc-debug` | Gegenprobe: Verhält sich der Code mit MSVC genauso? |

Die Presets setzen C++17 mit `CMAKE_CXX_EXTENSIONS=OFF`. Gebaut wird nach `build/<preset>/` im jeweiligen Teilprojekt.

Voraussetzungen in CLion: Unter *Settings → Build, Execution, Deployment → Toolchains* müssen die Toolchains `MinGW` und `Visual Studio 64bit` heißen. Die Presets verweisen per Name darauf. Bei `msvc-debug` zählt die 64-Bit-Variante. Mit der 32-Bit-Toolchain baut das Preset zwar, vergleicht aber etwas anderes als `build-all.ps1`.

Sanitizer gibt es im Gerüst nicht. Ob und wie sie bei Baustein 08 eingesetzt werden, hängt davon ab, was die Toolchain mitbringt. MinGW-GCC liefert `libasan` und `libubsan` üblicherweise nicht mit, MSVC kann nur AddressSanitizer. Baustein 08 baut deshalb nicht darauf auf.

### Warnstufen

Im `after/`-Code gilt die hohe Warnstufe (MSVC `/W4 /permissive-`, GCC `-Wall -Wextra -Wpedantic` und je nach Version `-Wuse-after-free` und `-Wdangling-reference`). Der Code baut warnungsfrei. Im `before/`-Code ist sie abgeschaltet, weil er absichtlich Leaks und Fehler enthält. Das regelt die `CMakeLists.txt` am Verzeichnisnamen, nur für das jeweilige Target.

Der `before/`-Code ist so geschrieben, wie ein sorgfältiger Entwickler es in C++98 getan hätte: Klassen, Referenzen, `std::` dort, wo Heap erlaubt ist. Er übersetzt mit `-std=c++98`. Reines C steht nur dort, wo es auch in C++-Projekten die Regel ist: Makros, `goto`-Aufräumen in Treibercode, C-APIs der Hardware- und Betriebssystemschicht. Ausnahme ist `03-move/b-sample-buffer`, das zeigt eine Rule of Five im Stil von C++11.

Im `after/`- und `solution/`-Code wird mit `{}` initialisiert, auch in Konstruktor-Initialisierungslisten. Runde Klammern stehen nur bei Containern, weil `std::vector<int> v{3}` etwas anderes ist als `v(3)`. Begründung und Ausnahmen: [`examples/06-compile-time/README.md`](examples/06-compile-time/README.md#stolpersteine).

Im `after/`-, `demo/`- und `solution/`-Code stehen Funktionen mit nachgestelltem Rückgabetyp (trailing return type, C++11): `auto main() -> int`, `auto read_block(int addr) -> ReadResult`, `auto operator=(const Device&) -> Device& = delete;`. Das gilt für freie Funktionen, Memberfunktionen und Operatoren, auch in den Codeblöcken der Dokumentation. Ausgenommen sind Konstruktoren, Destruktoren und Konvertierungsoperatoren, die keinen Rückgabetyp haben, und Funktionen mit abgeleitetem Rückgabetyp (`auto` ohne `->`, C++14). `before/` und `start/` bleiben im klassischen Stil, ebenso Doku-Ausschnitte, die diesen Code zitieren.

### Skripte

Beide liegen unter `templates/`:

```powershell
templates\build-all.ps1                  # alle Teilprojekte, nur MinGW
templates\build-all.ps1 -WithMsvc        # zusätzlich msvc-debug
templates\build-all.ps1 -Path examples\01-ownership-raii

templates\sync-templates.ps1             # meldet Abweichungen von den Vorlagen
templates\sync-templates.ps1 -Apply      # verteilt die Vorlagen in alle Teilprojekte
```

`CMakeLists.txt` und `CMakePresets.json` sind in allen Teilprojekten identisch. Änderungen gehören in `templates/` und werden von dort verteilt.

## 01 ownership-raii

### Worum es geht

Jede Ressource hat einen Besitzer: ein Dateihandle, ein Socket, ein Puffer, ein Mutex. Der Besitzer ist dafür verantwortlich, sie genau einmal freizugeben. Im klassischen C++ steht das nirgends im Code. Es steht in Kommentaren, in Namenskonventionen ("`create_` muss mit `destroy_` freigegeben werden") und im Kopf des Entwicklers, der die Funktion geschrieben hat. Jeder zusätzliche `return` und jede Exception ist eine Stelle, an der die Disziplin reißen kann.

In modernem C++ wird der Besitzer ein Objekt, und die Freigabe passiert automatisch, wenn das Objekt verschwindet.

### Grundlagen: Was du für diesen Baustein brauchst

Dieser Abschnitt erklärt die Bausteine, die in den Beispielen vorkommen. Wenn du sie schon kennst, überspring ihn.

#### Der Destruktor läuft immer

Ein lokales Objekt wird am Ende seines Blocks zerstört, und zwar auf **jedem** Weg hinaus: normales Blockende, `return`, `break`, Exception. Dabei wird sein Destruktor aufgerufen. Das ist keine neue Sprachfunktion, das gab es schon in C++98. Neu ist nur, dass wir es konsequent als Werkzeug einsetzen.

```cpp
auto f() -> void {
    Logger log;        // Konstruktor
    if (fehler) return; // Destruktor von log läuft hier
    arbeite();          // kann werfen: Destruktor läuft trotzdem
}                       // und hier
```

#### RAII

RAII steht für *Resource Acquisition Is Initialization*. Der Name ist unglücklich, die Idee ist einfach:

- Die Ressource wird im **Konstruktor** erworben (Datei öffnen, Speicher holen, Mutex sperren).
- Sie wird im **Destruktor** freigegeben.
- Damit gilt: Die Ressource lebt genau so lange wie das Objekt.

Du schreibst das `fclose` also nicht mehr an jede Ausstiegsstelle, sondern einmal in den Destruktor. Der Compiler fügt den Aufruf an allen Ausstiegsstellen ein. Du kannst ihn nicht mehr vergessen.

#### Smart pointer, hier `std::unique_ptr`

Ein smart pointer ist ein Objekt, das sich wie ein Zeiger benutzen lässt und zugleich Besitzer ist. `std::unique_ptr<T>` (ab C++11, Header `<memory>`) ist der einfachste:

- Er besitzt genau ein Objekt. Es gibt nie zwei Besitzer.
- Er ist **nicht kopierbar**. Der Compiler lehnt eine Kopie ab. Der Besitz kann nur weitergegeben werden (das ist Baustein 03, move).
- Im Destruktor gibt er das Objekt frei. Standardmäßig mit `delete`.

```cpp
std::unique_ptr<Buffer> p(new Buffer(1024));
p->fill();            // benutzt sich wie ein Zeiger
Buffer* raw = p.get(); // rohen Zeiger ansehen, Besitz bleibt bei p
                       // kein delete nötig
```

Ab C++14 gibt es `std::make_unique<Buffer>(1024)`. Es vermeidet das sichtbare `new`.

Wichtig für die Denkweise: Ein `unique_ptr` in einer Signatur oder einem Member **sagt**, wer besitzt. Ein roher Zeiger `T*` sagt das nicht. Er kann "gehört mir", "gehört dir" oder "nur ansehen" bedeuten.

#### Eigener Deleter: Ressourcen, die nicht mit `delete` enden

Ein `FILE*` wird nicht mit `delete` freigegeben, sondern mit `fclose`. `unique_ptr` nimmt deshalb einen zweiten Typparameter: den **Deleter**. Er wird statt `delete` aufgerufen.

```cpp
std::unique_ptr<FILE, FileCloser> f(std::fopen(path, "r"));
```

Der Deleter muss etwas sein, das man mit dem Zeiger aufrufen kann: `FileCloser{}(ptr)`.

#### Funktionsobjekt

Ein Funktionsobjekt ist ein Objekt einer Klasse, die `operator()` definiert. Man ruft es wie eine Funktion auf:

```cpp
struct FileCloser {
    auto operator()(FILE* f) const -> void { std::fclose(f); }
};

FileCloser close;
close(handle);      // sieht aus wie ein Funktionsaufruf, ist aber ein Objekt
```

Warum nicht einfach einen Funktionszeiger `&std::fclose` als Deleter? Das geht, hat aber zwei Nachteile: Der Zeiger wird in jedem `unique_ptr` mitgespeichert, und der Aufruf ist für den Compiler schwerer zu inlinen. Ein leeres Funktionsobjekt kostet dagegen keinen Speicher, der Typ selbst legt fest, was aufgerufen wird. Außerdem kann ein Funktionsobjekt Zustand tragen, eine Funktion nicht. Das braucht man später bei Lambdas (Baustein 07) wieder, ein Lambda ist nichts anderes als ein vom Compiler erzeugtes Funktionsobjekt.

#### Typalias mit `using`

`using FilePtr = std::unique_ptr<FILE, FileCloser>;` ist die C++11-Schreibweise für `typedef`. Sie liest sich von links nach rechts ("FilePtr ist ...") und funktioniert auch für Templates.

### Beispiel a: Datei lesen

Pfad: [`examples/01-ownership-raii/a-file/before`](examples/01-ownership-raii/a-file/before/main.cpp) und [`.../after`](examples/01-ownership-raii/a-file/after/main.cpp).

`read_header` öffnet eine Datei und prüft die Kopfzeile. In `before` steckt das `FILE*` in einer Klasse `TextFile` mit `open()` und `close()`, aber ohne schließenden Destruktor, weil die Klasse kopiert wird und jede Kopie dasselbe Handle schließen würde:

```cpp
TextFile f;
if (!f.open(path, "r")) return false;
if (!f.read_line(out)) return false;                  // Datei bleibt offen
if (out.compare(0, 7, "SEMINAR") != 0) return false;  // Datei bleibt offen
f.close();
return true;
```

Der Fehlerpfad vergisst das `close()`. Der Zähler im Beispiel zeigt nach vier Aufrufen zwei offene Handles. Den Fehler findet man beim Lesen nur, wenn man bei jedem `return` nachzählt.

In `after` hält ein `FilePtr` das Handle:

```cpp
FilePtr f = tracked_fopen(path, "r");
if (!f) return false;
if (!std::fgets(buf, sizeof buf, f.get())) return false;
```

Es gibt kein `fclose` mehr in der Funktion. Jeder Ausstieg schließt die Datei, und man kann den Fehler nicht mehr machen. Ein früher `return` ist jetzt unproblematisch.

**Frage an dich:** Wo steht in `before`, wer die Datei schließen muss? Und wo steht es in `after`?

### Beispiel b: Mehrere Ressourcen

Pfad: [`examples/01-ownership-raii/b-cleanup/before`](examples/01-ownership-raii/b-cleanup/before/main.cpp) und [`.../after`](examples/01-ownership-raii/b-cleanup/after/main.cpp).

`send_report` öffnet eine Datei, legt einen Puffer an und öffnet eine Verbindung. Jeder Schritt kann scheitern. In `before` steht vor jedem `return` der Cleanup, in umgekehrter Reihenfolge der Beschaffung. Später kommt ein zweites Senden dazu. Der neue Fehlerzweig kopiert den Cleanup, aber das `conn_close` fehlt. Der Zähler zeigt es nur in einem von vier Testfällen.

In `after` hat jede Ressource einen Besitzer-Typ (`FilePtr`, `BufPtr`, `ConnPtr`). Die Funktion enthält nur noch frühe `return false`:

```cpp
FilePtr f{std::fopen(path, "r")};
if (!f) return false;
ConnPtr conn{conn_open()};
if (conn_send(conn.get(), buf.get(), n, fail) != 0) return false;  // kein Cleanup nötig
```

Die Freigabe läuft in umgekehrter Reihenfolge der Deklaration. Das garantiert die Sprache, nicht die Disziplin.

So sieht das für den Fall aus, dass das zweite Senden scheitert. Die senkrechten Balken sind die Lebensdauern der drei Besitzer:

```mermaid
sequenceDiagram
    participant S as send_report
    participant f as f : FilePtr
    participant buf as buf : BufPtr
    participant conn as conn : ConnPtr
    S->>f: fopen(path)
    activate f
    S->>buf: new char[256]
    activate buf
    S->>conn: conn_open()
    activate conn
    S->>conn: zweites conn_send scheitert
    Note over S: return false
    S->>conn: Destruktor ruft conn_close
    deactivate conn
    S->>buf: Destruktor ruft delete[]
    deactivate buf
    S->>f: Destruktor ruft fclose
    deactivate f
    Note over S,conn: Bei jedem return dieselbe Reihenfolge, rückwärts zur Konstruktion. Zerstört wird nur, was schon konstruiert ist.
```

Beim Ausstieg „keine Datei“ ist nur `f` konstruiert, und zwar leer. Ein leerer `unique_ptr` ruft seinen Deleter nicht auf, es wird also auch kein `fclose(nullptr)` versucht.

**Frage an dich:** Welcher `return` in `before` räumt nicht alles auf? Wie lange hast du gesucht?

### Beispiel c: Besitzen und benutzen in einer Klasse

Pfad: [`examples/01-ownership-raii/c-facade-table/demo`](examples/01-ownership-raii/c-facade-table/demo/main.cpp), Klasse in [`facade/Table.h`](examples/01-ownership-raii/c-facade-table/demo/facade/Table.h).

Eine Fassade `Table` versteckt eine kleine Datenbank-Schnittstelle aus fünf Klassen. Sie besitzt Verbindung, Statement und ResultSet über `std::unique_ptr`-Member und gibt intern nur Referenzen heraus: benutzen ja, besitzen nein. Die Erläuterungen stehen als Kommentar in `Table.h`.

**Frage an dich:** Woran erkennst du in `Table`, welcher Zeiger besitzt und welcher nur benutzt?

### Übung

Pfad: [`exercises/01-ownership-raii`](exercises/01-ownership-raii/), Aufgabenstellung in [`task.md`](exercises/01-ownership-raii/task.md).

Eine Funktion holt ein Messgerät und eine Datei und gibt beide an jedem Ausgang von Hand frei. Ein Ausgang vergisst etwas. Du findest ihn zuerst durch Lesen, dann stellst du die Funktion auf Besitzer-Typen um, bis keine Freigabe mehr darin steht.

Aufgabe 2 (nur [`task.md`](exercises/01-ownership-raii/task.md), ohne Startcode): ein Stapel fester Größe als Klassen-Template `Stack<T, Size>` auf `std::array`, von Grund auf gebaut, mit einem Index auf das nächste freie Feld, einer `StapelException` bei vollem oder leerem Stapel und den fünf Spezialfunktionen (Rule of five). Danach der Umbau auf die Rule of zero.

Ausführlich, mit Stolpersteinen und Diskussionspunkten: [`examples/01-ownership-raii/README.md`](examples/01-ownership-raii/README.md).

## 02 value-semantics

### Worum es geht

Ein Wert enthält seine Daten selbst, statt auf fremde Daten zu zeigen, und die Daten leben genau so lange wie er. Im klassischen C++ werden Ergebnisse oft über Out-Parameter hinausgereicht, und Objekte merken sich Adressen fremder Daten. Beides spart scheinbar Kopien und verschiebt Verantwortung zum Aufrufer: Er muss Speicher bereitstellen, ihn richtig vorbelegen, darf Ein- und Ausgabe nicht vermischen und muss dafür sorgen, dass die Daten lange genug leben. Nichts davon steht in der Signatur.

Die neue Frage lautet nicht „Wie vermeide ich die Kopie?“, sondern „Wem gehören die Daten?“. Gehören sie dem Ergebnis, wird es per Wert zurückgegeben. Gehören sie dem Objekt, enthält das Objekt sie per Wert.

### Beispiele

| Beispiel | Zeigt |
|---|---|
| [`a-out-param`](examples/02-value-semantics/a-out-param/) | Out-Parameter, der vorbelegt sein muss: der zweite Aufruf mischt zwei Messblöcke |
| [`b-shared-buffer`](examples/02-value-semantics/b-shared-buffer/) | Frames, die sich nur die Adresse des Empfangspuffers merken: dreimal dieselbe Nachricht |
| [`c-copy-count`](examples/02-value-semantics/c-copy-count/) | Wie oft wirklich kopiert wird, gezählt |

**Frage an dich:** Wie viele Kopien entstehen bei `Probe b = make_named();`? Erst vermuten, dann `c-copy-count` laufen lassen.

### Übung

Pfad: [`exercises/02-value-semantics`](exercises/02-value-semantics/), Aufgabenstellung in [`task.md`](exercises/02-value-semantics/task.md).

Eine Kanalkonfiguration wird über Out-Parameter aufgebaut, und zwei Werte in der Ausgabe sind falsch. Du findest die Ursachen durch Lesen und stellst dann auf Rückgabe per Wert um.

Ausführlich, mit Stolpersteinen und Diskussionspunkten: [`examples/02-value-semantics/README.md`](examples/02-value-semantics/README.md).

## 03 move

### Worum es geht

Ein Typ, der eine Ressource hält, darf nicht kopiert werden. Im klassischen C++ heißt das: Er ist unbeweglich, wandert als Zeiger durchs Programm, und wem er gehört, steht im Kommentar. Move (C++11) ist die fehlende Operation: Der Besitz geht von einem Objekt auf ein anderes über, ohne dass die Ressource verdoppelt wird. Dann kann ein nicht kopierbarer Typ zurückgegeben, in einen `std::vector` gestellt und an eine Funktion übergeben werden, die ihn behält.

`std::move` bewegt dabei nichts. Es ist ein Cast, und ob verschoben wird, entscheidet der Typ. Move-Operationen gehören `noexcept`, sonst kopiert `std::vector` beim Wachsen.

### Beispiele

| Beispiel | Zeigt |
|---|---|
| [`a-move-is-cast`](examples/03-move/a-move-is-cast/) | `std::move` ist ein Cast; auf `const` wird still kopiert |
| [`b-sample-buffer`](examples/03-move/b-sample-buffer/) | Rule of Five falsch und richtig: Leck bei der Move-Zuweisung, Kopien im `vector` ohne `noexcept` |
| [`c-pool-deleter`](examples/03-move/c-pool-deleter/) | Ein Deleter mit Zustand wandert beim Move mit, und `reset` tauscht ihn nicht |

**Frage an dich:** Was gibt `c-pool-deleter` in den fünf Schritten aus? Erst aufschreiben, dann laufen lassen.

### Übung

Pfad: [`exercises/03-move`](exercises/03-move/), Aufgabenstellung in [`task.md`](exercises/03-move/task.md).

Ein Geräte-Handle im C++98-Stil ist nicht kopierbar und wandert deshalb als Zeiger durchs Programm, ein Deskriptor bleibt offen. Du machst das Handle verschiebbar und stellst auf Werte um, ohne `new` und `delete`.

Ausführlich, mit Stolpersteinen und Diskussionspunkten: [`examples/03-move/README.md`](examples/03-move/README.md).

### Anhang zu move: `std::forward`

Zum Nachlesen, ohne Übung. `std::forward` gehört zu move, weil es dieselbe Frage stellt: Darf aus diesem Objekt verschoben werden? Gebraucht wird es aber nur in Templates, deshalb kommt es im Seminar frühestens in Baustein 06 vor. Lesen können sollte man es trotzdem, denn es steht in jedem `emplace` und in jeder Fabrikfunktion der Standardbibliothek.

#### Das Problem

Eine Funktion soll ihr Argument an einen Konstruktor oder eine andere Funktion weiterreichen, und zwar so, wie es hereinkam: als lvalue, wenn der Aufrufer ein benanntes Objekt übergeben hat (dann wird kopiert), als rvalue, wenn er ein temporäres Objekt oder `std::move(x)` übergeben hat (dann wird verschoben). Typische Fälle sind `emplace_back`, `std::make_unique` und Wrapper, die vor dem eigentlichen Aufruf eine Sperre nehmen oder messen.

Ohne Templates schreibt man dafür zwei Überladungen, eine mit `const Frame&` und eine mit `Frame&&`. Bei einem Parameter geht das. Bei drei Parametern sind es acht Überladungen, bei n Parametern 2^n.

#### Forwarding reference

In einem Template ist `T&&` mit abgeleitetem `T` keine rvalue-Referenz, sondern eine *forwarding reference* (C++11; der Begriff steht seit C++17 im Standard, vorher war bei Scott Meyers *universal reference* üblich). Sie bindet an alles, und `T` merkt sich, was übergeben wurde:

```cpp
template <typename T>
auto put(T&& arg) -> void;

Frame f;
put(f);             // lvalue: T = Frame&, Parameter Frame& && -> Frame&
put(Frame{});       // rvalue: T = Frame,  Parameter Frame&&
put(std::move(f));  // rvalue: T = Frame,  Parameter Frame&&
```

Möglich macht das *reference collapsing* (C++11): Eine Referenz auf eine Referenz wird zu `&`, sobald eine der beiden `&` ist. Nur `&& &&` ergibt `&&`. Schreiben darf man `Frame& &&` nicht direkt, es entsteht nur bei Ableitung, über Typaliase und mit `decltype`.

Eine forwarding reference ist es nur, wenn genau `T&&` dasteht und `T` an dieser Stelle abgeleitet wird:

| Schreibweise | Was es ist |
|---|---|
| `template <typename T> void f(T&& x)` | forwarding reference |
| `auto&& x = ausdruck;` | forwarding reference (C++11) |
| `[](auto&& x) { ... }` | forwarding reference (generisches Lambda, C++14) |
| `void f(Device&& d)` | rvalue-Referenz, kein Template |
| `template <typename T> void f(const T&& x)` | rvalue-Referenz, wegen `const` |
| `template <typename T> void f(std::vector<T>&& v)` | rvalue-Referenz, `T&&` steht nicht allein |
| `template <typename T> class Queue { void push(T&& x); };` | rvalue-Referenz: `T` steht beim Aufruf von `push` schon fest |

Die letzte Zeile ist die häufigste Verwechslung. `Queue<Frame>::push` nimmt `Frame&&` und sonst nichts. Deshalb hat `std::vector` ein `push_back(const T&)` und ein `push_back(T&&)`, aber nur ein `emplace_back(Args&&...)`, das selbst ein Template ist.

#### Das Problem im Problem

Im Rumpf hat der Parameter einen Namen, und alles mit Namen ist ein lvalue, auch wenn sein Typ `Frame&&` ist:

```cpp
template <typename T>
auto put(T&& arg) -> void {
    queue_.push_back(arg);             // immer Kopie
    queue_.push_back(std::move(arg));  // immer Move, auch aus dem f des Aufrufers
}
```

Die erste Zeile verschenkt den Move. Die zweite verschiebt aus einem Objekt, das der Aufrufer noch benutzen will: Nach `put(f)` ist `f` verlassen, ohne dass an der Aufrufstelle `std::move` steht.

#### `std::forward`

`std::forward<T>(arg)` (C++11, Header `<utility>`) ist ein bedingter Cast. Ist `T` eine lvalue-Referenz, bleibt `arg` ein lvalue. Sonst wird es ein rvalue. Im Kern ist es `static_cast<T&&>(arg)`, reference collapsing erledigt den Rest.

```cpp
template <typename T>
auto put(T&& arg) -> void {
    queue_.push_back(std::forward<T>(arg)); // Kopie bei lvalue, Move bei rvalue
}
```

`std::move` castet immer, `std::forward` nur, wenn das Argument ein rvalue war. Beide bewegen nichts. Was passiert, entscheidet wie bei `std::move` der Konstruktor, der danach ausgewählt wird.

Der Weg eines Arguments durch `put`, links der Aufruf, rechts die Überladung von `push_back`, die am Ende gewählt wird:

```mermaid
flowchart LR
    A1["put(f)<br/>lvalue"] --> T1["T = Frame#amp;"] --> P1["Frame#amp; #amp;#amp;<br/>wird Frame#amp;"] --> F1["std::forward#lt;T#gt;(arg)<br/>bleibt lvalue"] --> K1["push_back(const Frame#amp;)<br/>Kopie"]
    A2["put(Frame{})<br/>rvalue"] --> T2["T = Frame"] --> P2["Frame#amp;#amp;"] --> F2["std::forward#lt;T#gt;(arg)<br/>wird rvalue"] --> K2["push_back(Frame#amp;#amp;)<br/>Move"]
```

In der oberen Zeile entscheidet reference collapsing, in der unteren gibt es nichts zu kollabieren. `std::forward<T>` ist in beiden Zeilen derselbe Ausdruck, nur `T` ist verschieden.

Mit variadischen Templates (C++11) geht das für beliebig viele Argumente. So sieht ein `emplace` in einem Ringpuffer mit festem Speicher aus, ohne Heap:

```cpp
template <typename... Args>
auto emplace(Args&&... args) -> T& {
    void* slot = next_free_slot();                       // fester Speicher
    return *::new (slot) T(std::forward<Args>(args)...); // placement new, <new>
}

devices.emplace(bus, 0x40);   // konstruiert direkt im Slot, kein temporäres Objekt
```

`std::make_unique` (C++14) ist dasselbe Muster mit `new`. Auf einer C++11-Toolchain schreibt man es sich selbst, die Fassung für Einzelobjekte ist drei Zeilen lang:

```cpp
template <typename T, typename... Args>
auto make_unique(Args&&... args) -> std::unique_ptr<T> {
    return std::unique_ptr<T>(new T(std::forward<Args>(args)...));
}
```

Ein Wrapper, der unter einer Sperre aufruft, reicht sowohl das Funktionsobjekt als auch die Argumente weiter:

```cpp
template <typename F, typename... Args>
decltype(auto) with_lock(std::mutex& m, F&& f, Args&&... args) {   // decltype(auto): C++14
    std::lock_guard<std::mutex> lock(m);
    return std::forward<F>(f)(std::forward<Args>(args)...);
}
```

In C++11 braucht das einen nachgestellten Rückgabetyp mit `decltype(...)`. Ab C++17 ruft man `std::invoke(std::forward<F>(f), std::forward<Args>(args)...)` auf (Header `<functional>`), dann gehen auch Zeiger auf Memberfunktionen.

#### Was man wissen muss

- Das Template-Argument von `std::forward` muss der abgeleitete Typ sein, also `T` aus `T&&`. `std::forward(arg)` ohne Argument kompiliert absichtlich nicht: Der Parameter von `std::forward` ist nicht ableitbar, weil die Information in `T` steckt und nicht in `arg`.
- In generischen Lambdas (C++14) gibt es kein benanntes `T`. Dort schreibt man `std::forward<decltype(x)>(x)`. Das funktioniert, weil `std::forward<Frame&&>` dasselbe liefert wie `std::forward<Frame>`.
- `auto&&` in einer range-for-Schleife (`for (auto&& frame : frames)`) bindet an alles, auch an die Proxy-Objekte von `std::vector<bool>`. Das ist der übliche Grund, warum es in generischem Code steht.

#### Fallstricke

**Zweimal forwarden.** `std::forward` kann verschieben. Wer dasselbe Argument zweimal weiterreicht, übergibt beim zweiten Mal womöglich ein verlassenes Objekt:

```cpp
template <typename T>
auto store(T&& frame) -> void {
    log_.push_back(std::forward<T>(frame));    // bei rvalue: Move
    queue_.push_back(std::forward<T>(frame));  // bekommt einen leeren Frame
}
```

Nur beim letzten Gebrauch forwarden, vorher als lvalue verwenden.

**Falscher Typ in den spitzen Klammern.** `std::forward<Frame>(f)` mit einem beliebigen `f` ist ein `std::move`. Steht dort nicht der abgeleitete Typ, ist es kein Weiterreichen mehr, sondern ein versteckter Move.

**Ein Forwarding-Konstruktor kapert die Kopie.**

```cpp
class Connection {
public:
    template <typename S>
    explicit Connection(S&& endpoint) : endpoint_(std::forward<S>(endpoint)) {}
private:
    std::string endpoint_;
};

Connection a{"10.0.0.1:502"};
Connection b{a};   // wählt den Template-Konstruktor, nicht den Kopierkonstruktor
```

`a` ist ein nicht-`const` lvalue. Das Template wird mit `S = Connection&` zu `Connection(Connection&)` und passt damit besser als der Kopierkonstruktor `Connection(const Connection&)`, der ein `const` ergänzen müsste. Hier endet das mit einem Compilefehler, dessen Meldung auf `endpoint_` zeigt statt auf die Kopie. Passt die Konvertierung zufällig, kompiliert es und tut etwas anderes. Abhilfe in C++14 ist eine Einschränkung des Templates:

```cpp
template <typename S,
          typename = std::enable_if_t<std::is_constructible<std::string, S&&>::value>>
explicit Connection(S&& endpoint) : endpoint_(std::forward<S>(endpoint)) {}
```

In C++11 heißt es `typename std::enable_if<...>::type`. Für einen einzelnen Parameter ist es oft einfacher, ganz auf das Template zu verzichten: `explicit Connection(std::string endpoint) : endpoint_(std::move(endpoint)) {}`. Das kostet einen zusätzlichen Move und ist dafür eine normale Funktion.

**Was sich nicht forwarden lässt.** Ein paar Argumente gehen durch eine forwarding reference anders oder gar nicht durch:

- `NULL` und `0` werden als Ganzzahl abgeleitet, nicht als Zeiger. `emplace(NULL)` scheitert, wenn der Konstruktor einen Zeiger erwartet. `nullptr` (C++11) funktioniert.
- Eine geschweifte Liste hat keinen Typ, der sich ableiten ließe: `std::make_unique<std::vector<int>>({1, 2, 3})` kompiliert nicht. Erst eine Variable anlegen oder `std::initializer_list<int>{1, 2, 3}` schreiben.
- Ein Bitfeld kann nicht an eine nicht-`const` Referenz gebunden werden. `emplace(reg.mode)` mit einem Bitfeld `mode` scheitert. Erst in eine lokale Variable kopieren.
- Der Name einer überladenen Funktion ist kein Typ. `with_lock(m, reset, dev)` scheitert, wenn es mehrere `reset` gibt. Ein Lambda drumherum löst das.

#### Merksatz

`std::move` sagt: Ich gebe den Besitz ab. `std::forward` sagt: Ich gebe weiter, wie ich es bekommen habe, und das geht nur in einem Template.

## 04 types-invariants

### Worum es geht

Eine Invariante ist eine Aussage über ein Objekt, die gilt, solange es lebt: Der Port ist konfiguriert, die Stützstellen sind sortiert, der Puls ist nicht länger als die Periode. Im klassischen C++ stehen solche Regeln im Kommentar, und ob sie gelten, hängt davon ab, dass jeder Aufrufer sie kennt. Hier wandern sie in den Typ: Der Konstruktor stellt die Invariante her (`init()` verschwindet), `enum class` und starke Typen wie `std::chrono` verhindern ungültige und vertauschte Werte, `const` und private Member schützen den Rest. Objektorientierung ohne Vererbung.

### Beispiele

| Beispiel | Zeigt |
|---|---|
| [`a-init-method`](examples/04-types-invariants/a-init-method/) | `init()` mit vertauschten Argumenten und vergessenem Aufruf, dagegen ein Konstruktor, der nicht scheitern kann |
| [`b-strong-types`](examples/04-types-invariants/b-strong-types/) | Sekunden statt Millisekunden, vertauschte `int`-Parameter, dagegen `std::chrono` und kleine eigene Typen |
| [`c-const-invariant`](examples/04-types-invariants/c-const-invariant/) | Ein Getter gibt das Innere heraus und die Sortierung geht kaputt, dagegen `const` und eine prüfende Änderungsfunktion |

**Frage an dich:** Such in deinem Projekt eine Klasse mit `init()`. Was passiert, wenn man sie vorher benutzt?

### Übung

Pfad: [`exercises/04-types-invariants`](exercises/04-types-invariants/), Aufgabenstellung in [`task.md`](exercises/04-types-invariants/task.md).

Ein PWM-Ausgang mit öffentlichen Feldern, `init()` und `int` für alles liefert drei falsche Ausgaben. Du verlegst die Regeln aus dem Kommentar in den Typ.

Ausführlich, mit Stolpersteinen und Diskussionspunkten: [`examples/04-types-invariants/README.md`](examples/04-types-invariants/README.md).

### Anhang zu types-invariants: Virtuelle Aufrufe im Konstruktor

Zum Nachlesen, ohne Übung. Der Anhang beantwortet einen Einwand aus dem Seminar: „Wir brauchen `init()`, weil die Basisklasse beim Erzeugen virtuelle Funktionen aufrufen muss.“ Er benutzt deshalb Vererbung, die das Seminar sonst meidet. Code: [`examples/04-types-invariants/d-virtual-in-constructor`](examples/04-types-invariants/d-virtual-in-constructor/) mit den Teilprojekten `before`, `after-arg` und `after-factory`.

#### Das Problem

Eine Basisklasse `Device` will im Konstruktor wissen, welches Registerfenster das Gerät belegt, und es danach testen. Beides hängt vom Gerät ab, also ist es virtuell. Im Konstruktor der Basis ist der Aufruf aber nicht polymorph: Während `Device::Device()` läuft, ist das Objekt ein `Device`. Der `Uart`-Teil existiert noch nicht, seine Member sind noch nicht initialisiert. Der Aufruf landet in `Device::region()`. Wäre die Funktion pure virtual, wäre es undefined behavior, in der Praxis meist ein Abbruch mit „pure virtual function call“. Das gilt in C++98 genauso wie in C++17.

```cpp
Device() : base_(0), ready_(false) {
    std::printf("region() = 0x%08X\n", region());   // Device::region(), nicht Uart::region()
}
```

Die klassische Antwort ist `init()`, das Fenster und Selbsttest nach dem Konstruktor nachholt. Damit hat jedes Gerät zwei Zustände, und jeder Aufrufer muss wissen, in welchem es ist. In `before` ignoriert einer das Ergebnis von `init()`, ein anderer vergisst den Aufruf, und beides fällt erst bei `write` auf.

Das Problem ist echt, aber `init()` ist nicht die einzige Lösung, sondern meistens die schlechteste. Es gibt zwei bessere.

#### Variante 1: Nach oben reichen statt nach unten fragen

Meist will die Basis kein Verhalten, sondern Daten: eine Adresse, eine Puffergröße, einen Namen. Die berechnet die abgeleitete Klasse und gibt sie dem Basis-Konstruktor als Argument ([`after-arg`](examples/04-types-invariants/d-virtual-in-constructor/after-arg/main.cpp)):

```cpp
class Uart final : public Device {
public:
    Uart(UartPort port, std::uint32_t baud) : Device{window_for(port)}, baud_{baud} {
        // Device ist fertig, baud_ ist gesetzt: hier ist alles Geraetespezifische erlaubt
    }
private:
    static constexpr auto window_for(UartPort port) -> RegisterWindow;
    std::uint32_t baud_;
};
```

`window_for` ist `static` (oder eine freie Funktion), weil sie vor dem Konstruktor von `Device` läuft und kein Member von `Uart` anfassen darf. `Device` hat danach keine virtuelle Funktion mehr und einen `protected` Konstruktor, der die Invariante vollständig herstellt. Was nur `Uart` tun kann, steht im Rumpf des `Uart`-Konstruktors. Der läuft, wenn die Basis fertig ist.

Grenze: Das funktioniert, solange nichts davon scheitern kann. Ein Konstruktor ohne Exceptions hat keinen Weg, einen Fehler zu melden.

#### Variante 2: Zwei Phasen, aber versteckt

Wenn nach der Konstruktion wirklich etwas Polymorphes laufen muss, das scheitern kann, bleibt es bei zwei Schritten. Den zweiten macht aber nicht mehr der Aufrufer, sondern eine Fabrik, und die gibt nur fertige Objekte heraus ([`after-factory`](examples/04-types-invariants/d-virtual-in-constructor/after-factory/main.cpp)):

```cpp
class Device {
public:
    template <class D, class... Args>
    [[nodiscard]] static auto create(Args&&... args) -> std::optional<D> {
        D dev(std::forward<Args>(args)...);
        if (!dev.start()) return std::nullopt;   // dev ist fertig: probe() ist polymorph
        return std::optional<D>{std::move(dev)};
    }
private:
    auto start() -> bool;                  // gemeinsamer Ablauf, frueher init()
    virtual auto probe() -> bool = 0;      // geraetespezifisch, kann scheitern
};

class Uart final : public Device {
    friend class Device;                   // nur Device::create darf konstruieren
    Uart(UartPort port, std::uint32_t baud);
    auto probe() -> bool override;
};
```

`start()` und `probe()` sind privat, der Konstruktor von `Uart` auch. Außerhalb von `create` gibt es kein ungestartetes `Uart`. Der Aufrufer sieht nur das Ergebnis:

```cpp
if (const auto debug = Device::create<Uart>(UartPort::usart1, 115200u)) {
    debug->write("start");
}
```

Kein Heap: Das Objekt liegt im `std::optional`. Dafür muss `D` verschiebbar sein, deshalb hat `Device` einen geschützten `= default`-Move-Konstruktor und einen geschützten, nicht virtuellen Destruktor (nicht über `Device*` löschen). Wer stattdessen `std::unique_ptr<D>` zurückgibt, braucht keinen Move, aber dynamische Allokation.

Sprachmittel: variadische Templates und `std::forward` (C++11, siehe Anhang zu move), `std::optional`, `[[nodiscard]]` und `std::is_base_of_v` (C++17). In C++14 geht dasselbe mit einem eigenen Ergebnistyp oder `std::unique_ptr` statt `optional`.

#### Was man wissen muss

- Entscheidungsregel: Zuerst Variante 1. Variante 2 nur, wenn nach der Konstruktion etwas Polymorphes laufen muss **und** scheitern kann. Was nicht scheitern kann und nur die abgeleitete Klasse betrifft, gehört in deren Konstruktor.
- Die Reihenfolge der Konstruktion ist fest: erst die Basen, dann die Member in Deklarationsreihenfolge, dann der Rumpf. Erst im Rumpf der am weitesten abgeleiteten Klasse ist das ganze Objekt da.
- Der Destruktor ist das Spiegelbild: Im Destruktor der Basis ist der abgeleitete Teil schon zerstört, virtuelle Aufrufe landen wieder in der Basis.
- Die Fabrik ist zugleich der Weg, Konstruktionsfehler ohne Exceptions zu melden. Das ist Baustein 05.

#### Fallstricke

**Indirekte Aufrufe.** Ruft der Basis-Konstruktor eine nicht-virtuelle Hilfsfunktion auf, die ihrerseits virtuell aufruft, passiert dasselbe, nur schwerer zu sehen.

**CRTP hilft nicht.** `static_cast<Derived*>(this)->region()` im Basis-Konstruktor ruft zwar die abgeleitete Funktion auf, aber auf einem Objekt, das noch nicht konstruiert ist. Das ist undefined behavior, sobald sie einen Member liest.

**`std::make_unique` und `optional::emplace` sehen private Konstruktoren nicht.** Die Fabrik muss selbst konstruieren, wie in `after-factory`, oder einen Passkey-Typ übergeben, den nur sie erzeugen kann.

**Die Fabrik ruft `start()` nicht.** Dann ist es wieder `init()`, nur an anderer Stelle. Der zweite Schritt gehört in genau eine Funktion, und die ist der einzige Weg zum Objekt.

#### Merksatz

Im Konstruktor gibt es noch keine abgeleitete Klasse. Was sie beitragen muss, reicht sie als Argument hoch, oder eine Fabrik ruft es nachher auf.

## 05 error-handling

### Worum es geht

Im C-Stil besteht Fehlerbehandlung zum größten Teil aus Aufräumen: Jeder Fehlerpfad muss freigeben, was bis dahin belegt ist, und wer später einen Fehlerpfad einbaut, muss das wissen. Mit RAII räumen die Destruktoren auf, auf jedem Weg aus der Funktion, und jeder Fehlerpfad ist ein schlichtes `return` oder `throw`. Fehlercodes und Exceptions werden gleichrangig behandelt: Welches von beiden ein Projekt benutzt, ist eine Randbedingung. Der Gewinn liegt in beiden Fällen bei RAII.

### Beispiele

| Beispiel | Zeigt |
|---|---|
| [`a-cleanup-cascade`](examples/05-error-handling/a-cleanup-cascade/) | `goto cleanup` mit einem nachträglich eingebauten Fehlerpfad, der alles offen lässt, dagegen RAII mit Fehlercodes ohne Exceptions |
| [`b-exceptions`](examples/05-error-handling/b-exceptions/) | Dieselbe Aufgabe mit Exceptions: Die Hüllen prüfen und werfen, die Funktionen darüber enthalten nur Ablauf, behandelt wird an einer Stelle |
| [`c-commit-rollback`](examples/05-error-handling/c-commit-rollback/) | An einer Kopie rechnen und festschreiben, oder erst alles prüfen und dann übernehmen; Kopie mit `swap`, wenn die Regel vom Ergebnis abhängt: nichts Halbes nach einem Fehler |
| [`d-fallible-construction`](examples/05-error-handling/d-fallible-construction/) | Fabrikfunktion mit `std::optional` für ein Objekt, das es nicht immer geben kann |

**Frage an dich:** Wie viele Zeilen der Funktion mit den meisten Fehlerpfaden in deinem Projekt sind Aufräumen?

### Übung

Pfad: [`exercises/05-error-handling`](exercises/05-error-handling/), Aufgabenstellung in [`task.md`](exercises/05-error-handling/task.md).

Ein Schreibvorgang auf den Flash muss mit genau einem `commit` oder `abort` enden, und zwei Fehlerpfade halten sich nicht daran. Du baust RAII-Klassen für Sperre und Transaktion und stellst auf Fehlercodes um, im Zusatz auf Exceptions.

Ausführlich, mit Stolpersteinen und Diskussionspunkten: [`examples/05-error-handling/README.md`](examples/05-error-handling/README.md).

## 06 compile-time

### Worum es geht

In C ist der Präprozessor das Werkzeug für alles, was zur Übersetzungszeit feststehen soll. Er ersetzt Text: kein Typ, kein Gültigkeitsbereich, keine Klammern, die man nicht selbst hinschreibt, und Argumente werden so oft ausgewertet, wie sie im Ersatztext stehen. Generischer Code läuft über `void*` und eine Elementgröße. Modernes C++ holt das in die Sprache: `constexpr` für Konstanten und Berechnungen, `static_assert` für Prüfungen zur Compilezeit, Templates in der Dosis, die man zum Lesen und Benutzen braucht, und `auto` sowie `{}` als Schutz vor stillen Umwandlungen.

### Beispiele

| Beispiel | Zeigt |
|---|---|
| [`a-macros-constexpr`](examples/06-compile-time/a-macros-constexpr/) | Drei Makros, drei Fehler (fehlende Klammern, doppelte Auswertung), dagegen `constexpr`, `static_assert` und `std::max` |
| [`b-silent-conversions`](examples/06-compile-time/b-silent-conversions/) | Abschneiden, Vorzeichen, Gleitkomma nach `int`, dagegen `auto`, `{}` und ausdrückliches Runden |
| [`c-generic-buffer`](examples/06-compile-time/c-generic-buffer/) | Ringpuffer über `void*` mit falschem Element, dagegen ein Klassentemplate ohne Heap |

**Frage an dich:** Such in deinem Projekt ein funktionsartiges Makro. Ist jedes Argument geklammert, und wird jedes genau einmal ausgewertet?

### Übung

Pfad: [`exercises/06-compile-time`](exercises/06-compile-time/), Aufgabenstellung in [`task.md`](exercises/06-compile-time/task.md).

Ein UART wird über Makros konfiguriert, und drei der vier berechneten Werte sind falsch. Du ersetzt die Makros durch `constexpr`, `constexpr`-Funktionen und ein `enum class` und lässt den Compiler mit `static_assert` prüfen.

Ausführlich, mit Stolpersteinen und Diskussionspunkten: [`examples/06-compile-time/README.md`](examples/06-compile-time/README.md).

## 07 expressing-intent

### Worum es geht

Eine Indexschleife sagt, wie über Daten gelaufen wird, aber nicht, was dabei herauskommen soll. Zeiger plus Länge sind zwei Parameter, deren Zusammenhang nur in der Doku steht. Modernes C++ gibt den häufigen Fällen Namen und Typen: Algorithmen mit Lambdas statt Indexschleifen, `std::array` statt C-Array, `std::string_view` (C++17) und eine Span statt Zeiger plus Länge. Nichts davon allokiert. `std::span` ist erst C++20, deshalb liegt eine kleine eigene `Span<T>` in C++11 bei.

### Beispiele

| Beispiel | Zeigt |
|---|---|
| [`a-loops-algorithms`](examples/07-expressing-intent/a-loops-algorithms/) | Vier Indexschleifen, eine überspringt ein Element, dagegen `remove_if`, `count_if`, `min_element`, `find` |
| [`b-array-span`](examples/07-expressing-intent/b-array-span/) | `sizeof` auf Array-Parameter und eine vergessene Längenkorrektur, dagegen `std::array` und `Span` mit `subspan` |
| [`c-string-view`](examples/07-expressing-intent/c-string-view/) | `strtok` und Festpuffer schneiden ab und zerstören die Zeile, dagegen `string_view` und `from_chars` ohne Kopie |

**Frage an dich:** Nimm eine Funktion aus deinem Projekt mit einer Indexschleife. Welcher Algorithmus beschreibt, was sie tut?

### Übung

Pfad: [`exercises/07-expressing-intent`](exercises/07-expressing-intent/), Aufgabenstellung in [`task.md`](exercises/07-expressing-intent/task.md).

Das Ereignisprotokoll eines Geräts wird mit vier Indexschleifen über Zeiger und Anzahl ausgewertet, und eine liest an der falschen Stelle. Du ersetzt Array, Parameter und Schleifen durch `std::array`, `Span` und Algorithmen.

Ausführlich, mit Stolpersteinen und Diskussionspunkten: [`examples/07-expressing-intent/README.md`](examples/07-expressing-intent/README.md).

## 08 undefined-behavior

### Worum es geht

„Ich weiß, was der Compiler daraus macht“ trägt nicht mehr. Compiler optimieren auf Grundlage dessen, was der Standard garantiert, und für undefined behavior garantiert er nichts: Eine Überlaufprüfung nach der Addition fällt weg, ein Wert wird nach einem Schreibzugriff über einen anderen Zeigertyp nicht neu geladen, eine Referenz auf ein gestorbenes Objekt liefert irgendetwas. Im Debug-Build passiert davon nichts, erst `-O2` zeigt es. Der zweite Teil des Bausteins ist der Nachweis am erzeugten Code, dass die modernen Konstrukte nichts kosten.

### Beispiele

| Beispiel | Zeigt |
|---|---|
| [`a-signed-overflow`](examples/08-undefined-behavior/a-signed-overflow/) | Überlaufprüfung nach der Addition: Debug lehnt ab, Release nimmt an; dagegen Prüfung vor der Addition |
| [`b-strict-aliasing`](examples/08-undefined-behavior/b-strict-aliasing/) | Wort über `float*` beschrieben, über `uint32_t*` gelesen: Release liefert den alten Wert; dagegen `memcpy` |
| [`c-lifetime`](examples/08-undefined-behavior/c-lifetime/) | Referenz auf ein Member eines Temporärobjekts: Debug 20, Release 0; dagegen Rückgabe per Wert |
| [`godbolt`](examples/08-undefined-behavior/godbolt/) | Fünf Paare klassisch gegen modern zum Vergleich im Compiler Explorer: bei `-O2` gleicher Code |

Sanitizer: MinGW-GCC bringt weder ASan noch UBSan-Laufzeit mit. Jedes Teilprojekt hat deshalb die Presets `mingw-ubsan` (Trap-Modus, Absturz ohne Meldung) und `msvc-asan` (`/fsanitize=address`). Einzelheiten in der README des Bausteins.

**Frage an dich:** Mit welcher Optimierungsstufe testet ihr, und mit welcher liefert ihr aus?

### Übung

Pfad: [`exercises/08-undefined-behavior`](exercises/08-undefined-behavior/), Aufgabenstellung in [`task.md`](exercises/08-undefined-behavior/task.md).

Ein Telemetrie-Modul rechnet im Debug-Build richtig und im Release-Build dreimal falsch. Du findest die drei Arten undefined behavior mit dem Vergleich der Builds, mit Warnungen und mit den Sanitizer-Presets und beseitigst sie.

Ausführlich, mit Werkzeugtabelle, Stolpersteinen und Diskussionspunkten: [`examples/08-undefined-behavior/README.md`](examples/08-undefined-behavior/README.md).

## 09 concurrency-overview

### Worum es geht

C++98 kannte keine Threads. Nebenläufigkeit lief über pthread, Win32 oder ein RTOS, mit `lock` und `unlock` von Hand und einem Kommentar, welche Sperre welche Daten schützt. Seit C++11 gibt es `std::thread`, `std::mutex`, `std::lock_guard` und ein Speichermodell. Der Baustein ist bewusst ein Überblick mit drei Gedanken: Eine Sperre ist eine Ressource (`lock_guard` ist RAII). Ein data race ist undefined behavior, und `volatile` hilft nicht. Ein Thread ist eine Ressource, wer ihn startet, besitzt ihn. `async` und `condition_variable` stehen im Anhang (A3, A4).

### Beispiele

| Beispiel | Zeigt |
|---|---|
| [`a-lock-guard`](examples/09-concurrency-overview/a-lock-guard/) | Fehlerpfad vor dem `unlock`: Sperre bleibt belegt; dagegen Protokoll als Klasse mit `lock_guard` |
| [`b-data-race`](examples/09-concurrency-overview/b-data-race/) | Zwei Threads, ein `volatile`-Zähler: Messwerte gehen verloren; dagegen getrennte Zähler |
| [`c-thread-owner`](examples/09-concurrency-overview/c-thread-owner/) | Fehlerpfad ohne `join`: Thread bleibt liegen; dagegen `JoiningThread` (C++20: `std::jthread`) |
| [`d-thread-join`](examples/09-concurrency-overview/d-thread-join/) | Hund, Katze, Maus: `main` endet vor den Threads, `std::terminate`; dagegen alle einsammeln |
| [`e-visibility`](examples/09-concurrency-overview/e-visibility/) | Das gefütterte Schwein: Warteschleife auf ein ungeschütztes `int` läuft, hängt oder verschwindet je nach `-O`; dagegen `std::atomic`, und `condition_variable` statt aktivem Warten |
| [`f-bank-lock`](examples/09-concurrency-overview/f-bank-lock/) | Überweisungen ohne Sperre verlieren Geld; dagegen `std::mutex` und `lock_guard` |

Die `before`-Fassungen von a bis c benutzen eine simulierte Betriebssystem-API im C-Stil (`os_api.hpp`). d bis f arbeiten in beiden Fassungen mit `std::thread`.

**Frage an dich:** Welche Daten in eurem Code werden von mehr als einem Thread oder Interrupt angefasst, und wo steht, welche Sperre sie schützt?

### Übung

Pfad: [`exercises/09-concurrency-overview`](exercises/09-concurrency-overview/), Aufgabenstellung in [`task.md`](exercises/09-concurrency-overview/task.md).

Eine Messwerterfassung mit zwei Kanälen zählt falsch, verliert Ereignisse und lässt einen Thread liegen. Du stellst sie auf `std::thread`, `std::mutex` und `lock_guard` um.

Ausführlich, mit Stolpersteinen und Diskussionspunkten: [`examples/09-concurrency-overview/README.md`](examples/09-concurrency-overview/README.md).

## 10 cpp17-delta

### Worum es geht

Wer 01 bis 09 hinter sich hat, kennt einen großen Teil von C++17 schon: `optional` (05, 06), `string_view` und `from_chars` (07), `scoped_lock` (09), garantierte copy elision (01, 02), Fold Expressions (A8). Dieser Baustein sammelt den Rest. Jedes Sprachmittel holt eine Sache aus dem Kommentar in den Code: `optional` statt „true, wenn out gültig ist“, `[[nodiscard]]` statt „Rückgabewert prüfen!“, `[[fallthrough]]` statt `/* fallthrough */`, structured bindings statt `.first` und `.second`. Die `before`-Fassungen sind C++14.

### Beispiele

| Beispiel | Zeigt |
|---|---|
| [`a-optional`](examples/10-cpp17-delta/a-optional/) | `bool` plus Ausgabeparameter und Sonderwert `-1` gegen `std::optional`; ohne Heap |
| [`b-structured-bindings`](examples/10-cpp17-delta/b-structured-bindings/) | `.first`/`.second` gegen `auto [lo, hi]`; `if` mit Initialisierung |
| [`c-if-constexpr`](examples/10-cpp17-delta/c-if-constexpr/) | Tag dispatch mit vier Funktionen gegen eine mit `if constexpr`; `double` wird nicht mehr still zu `float` |
| [`d-ctad-attributes`](examples/10-cpp17-delta/d-ctad-attributes/) | Verschachtelte Namespaces, `inline constexpr`, CTAD, `[[nodiscard]]`, `[[fallthrough]]`, `[[maybe_unused]]` |

Welche Toolchain was kann, steht als Tabelle in der README des Bausteins (nach Kenntnisstand, nicht geprüft).

**Frage an dich:** Welche drei Dinge aus diesen fünf Tagen nehmt ihr in euer nächstes Code-Review mit?

### Übung

Pfad: [`exercises/10-cpp17-delta`](exercises/10-cpp17-delta/), Aufgabenstellung in [`task.md`](exercises/10-cpp17-delta/task.md).

Ein Telemetrie-Protokoll im C++14-Stil wird auf C++17 gebracht, ohne dass sich die Ausgabe ändert.

Ausführlich, mit Stolpersteinen und Diskussionspunkten: [`examples/10-cpp17-delta/README.md`](examples/10-cpp17-delta/README.md).

## Anhang

Themen aus dem C++14-Kurs von 2021, die in den Bausteinen keinen eigenen Platz haben. Sie sind zum Nachlesen und für Fragen im Seminar gedacht, ohne Übung. Jedes Beispiel ist überarbeitet: realistische Domäne statt Demo-Klassen, und wo das Original einen Fehler hatte, ist er jetzt der Gegenstand des Beispiels.

| Anhang | Zeigt | Ab |
|---|---|---|
| [`A1-chrono`](examples/A1-chrono/) | Zeiteinheiten im Typ statt im Kommentar; `steady_clock` zum Messen | C++11, Literale C++14 |
| [`A2-random`](examples/A2-random/) | `rand() % n` ist verzerrt; Engine portabel, Verteilung nicht | C++11 |
| [`A3-async`](examples/A3-async/) | Ergebnis und Exception über `future`; verworfenes `future` serialisiert | C++11 |
| [`A4-condition-variable`](examples/A4-condition-variable/) | Warten statt Pollen; Warteschlange als Klasse mit `close()` | C++11, `optional` C++17 |
| [`A5-weak-ptr`](examples/A5-weak-ptr/) | Cache, der beobachtet statt besitzt; `lock()` statt `expired()` | C++11 |
| [`A6-function-bind`](examples/A6-function-bind/) | Lambda statt `bind`; `remove_if` ohne `erase`; Kosten von `std::function` | C++11/14 |
| [`A7-unordered-hash`](examples/A7-unordered-hash/) | Schlüssel als Typ; schlechter Hash, der nur mit GCC auffällt | C++11, structured bindings C++17 |
| [`A8-variadic`](examples/A8-variadic/) | Rekursion (C++11) gegen Fold Expression (C++17) | C++11/17 |
| [`A9-stateful-functor`](examples/A9-stateful-functor/) | Zustandsbehaftetes Funktionsobjekt mit `for_each`: Ergebnis über Rückgabewert, `std::ref` oder Lambda einsammeln | C++11 |

Die Beispiele bauen mit GCC 13.1 und MSVC 19.41. Wo sich die Ausgaben unterscheiden (A2, A6, A7), ist das Absicht und in der README des Beispiels erklärt.
