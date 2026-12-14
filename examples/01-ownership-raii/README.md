# 01-ownership-raii

## Worum es geht

Jede Ressource im Programm hat einen Besitzer: die eine Stelle, die dafür
verantwortlich ist, sie genau einmal wieder freizugeben. Ein Dateihandle, ein
Puffer, eine Verbindung, eine Sperre. Benutzen dürfen viele, aufräumen muss
genau einer.

Im klassischen C++ steht dieser Besitzer nirgends im Code. Ein `FILE*` sieht
gleich aus, ob er Eigentum bedeutet oder nur Zugriff. Wer freigibt, steht im
Kommentar, im Funktionsnamen (`open`/`close`, `create`/`destroy`) oder im Kopf
dessen, der die Funktion geschrieben hat. Der Compiler weiß davon nichts und
kann deshalb auch nichts prüfen.

In diesem Baustein wird der Besitzer ein Objekt. Die Ressource lebt so lange
wie dieses Objekt, und die Freigabe steht im Destruktor, also genau einmal.
Dafür gibt es zwei Wege: `std::unique_ptr` mit eigenem Deleter (C++11) für
alles, was eine C-API mit Paar aus Beschaffen und Freigeben hat, und eine
kleine eigene RAII-Klasse für alles andere. Beides kommt ohne Exceptions und
ohne dynamische Allokation aus. Der Destruktor läuft bei `return` genauso wie
bei `throw`, und `unique_ptr` selbst fordert keinen Speicher an.

## Die Denkumstellung

Die alte Frage beim Lesen und Schreiben einer Funktion lautet: *Ist an jedem
Ausgang aufgeräumt?* Um sie zu beantworten, zählt man `return`s, verfolgt
Fehlerpfade und vergleicht Cleanup-Blöcke. Die Antwort gilt nur für den
heutigen Stand der Funktion. Der nächste zusätzliche Fehlerzweig stellt sie
neu, und zwar jemandem, der die Funktion nicht geschrieben hat.

Die neue Frage lautet: *Wem gehört diese Ressource?* Sie wird einmal
beantwortet, an der Stelle, an der die Ressource entsteht, und die Antwort
steht im Typ. Danach gibt es keine Ausgänge mehr, an denen man etwas
vergessen kann. Ein früher `return` ist kein Risiko mehr, sondern der
Normalfall.

Drei Verschiebungen gehören dazu:

- **Aufräumcode wandert von den Ausgängen zur Beschaffung.** Vorher stand
  `fclose` an jedem Ausgang. Nachher steht es einmal im Deleter, und die
  Funktion enthält gar keinen Aufräumcode mehr.
- **Die Reihenfolge der Freigabe ist keine Disziplin mehr.** Lokale Objekte
  werden in umgekehrter Reihenfolge ihrer Konstruktion zerstört. Das
  garantiert die Sprache, nicht der Entwickler.
- **Zugriff und Eigentum werden getrennt.** `f.get()` gibt den rohen Zeiger
  für Aufrufe an C-APIs heraus. Der Empfänger darf ihn benutzen, aber nicht
  freigeben und nicht aufbewahren. Ein Rohzeiger ist weiterhin richtig, er
  besitzt nur nichts mehr.

Kurz: Man hört auf, Ausgänge zu prüfen, und fängt an, Besitzer festzulegen.

## Beispiele

Jedes Beispiel ist ein eigenständiges Teilprojekt, a und b mit `before/` und
`after/`, c als einzelnes `demo/`. Jedes kann einzeln weitergegeben werden.

### a-file: Datei lesen (`FILE*`)

Pfad: [`a-file/before`](a-file/before/main.cpp), [`a-file/after`](a-file/after/main.cpp)

`read_header` öffnet eine Datei und prüft die Kopfzeile. In `before`
steckt das `FILE*` in einer Klasse `TextFile` im C++98-Stil, mit `open()`
und `close()`, aber ohne schließenden Destruktor: Die Klasse wird kopiert,
und jede Kopie würde dasselbe Handle schließen. Im Fehlerpfad (leere Datei,
falscher Kopf) fehlt das `close()`. Ein Zähler zeigt es: nach den vier
Aufrufen sind zwei Handles offen. Nichts im Code sagt, wer für das
Schließen zuständig ist.

In `after` hält ein `unique_ptr<FILE, FileCloser>` das Handle. `read_header`
enthält kein `fclose`, der Zähler bleibt bei 0, egal welcher Pfad genommen wird.

```cpp
using FilePtr = std::unique_ptr<FILE, FileCloser>;
FilePtr f = tracked_fopen(path, "r");
if (!f) return false;   // früher Ausstieg ist jetzt sicher
```

Frage im Seminar: Wo steht, wer die Datei schließt?

### b-cleanup: Mehrere Ressourcen (`goto`-Kaskade)

Pfad: [`b-cleanup/before`](b-cleanup/before/main.cpp), [`b-cleanup/after`](b-cleanup/after/main.cpp)

`send_report` öffnet eine Datei, legt einen Puffer an und öffnet eine
Verbindung. Jeder Schritt kann scheitern. In `before` steht vor jedem
`return` der Cleanup, in umgekehrter Reihenfolge der Beschaffung. Später kommt
ein zweites Senden dazu. Der neue Fehlerzweig kopiert den Cleanup, aber das
`conn_close` fehlt. Die Verbindung bleibt offen. Der Zähler zeigt es nur im
letzten Aufruf (`fail_at=2`). Die anderen drei Fälle sehen korrekt aus.

In `after` hat jede Ressource einen Besitzer-Typ (`FilePtr`, `BufPtr`,
`ConnPtr`). Die Funktion enthält nur noch frühe `return false`. Die Reihenfolge
der Freigabe ist die umgekehrte Reihenfolge der Deklaration, das garantiert die
Sprache.

```cpp
FilePtr f{std::fopen(path, "r")};
if (!f) return false;
ConnPtr conn{conn_open()};
if (conn_send(conn.get(), buf.get(), n, fail) != 0) return false;  // kein Cleanup nötig
```

Frage im Seminar: Welcher `return` räumt nicht alles auf?

### c-facade-table: Besitzen und benutzen in einer Klasse

Pfad: [`c-facade-table/demo`](c-facade-table/demo/main.cpp), Klasse in [`facade/Table.h`](c-facade-table/demo/facade/Table.h)

Eine kleine Datenbank-Schnittstelle (`db`) braucht fünf Objekte in fester
Reihenfolge: `DriverManager`, `Connection`, `Statement`, `ResultSet`,
`ResultSetMetaData`. Die Klasse `Table` versteckt das hinter `next()` und
`getString()`. Für diesen Baustein ist interessant, wie sie mit Zeigern
umgeht. Sie mischt bewusst zwei Arten:

- **besitzen:** `std::unique_ptr` als Member für Verbindung, Statement und
  ResultSet. `Table` ist der einzige Besitzer, ein Destruktor steht nirgends.
- **benutzen:** Die privaten `get`-Funktionen geben `db::Connection&`,
  `db::Statement&` usw. heraus. Das ist ein nicht besitzender Zugriff, wie ein
  roher Zeiger, der nie null ist.

Die Erläuterungen stehen als Kommentar in `Table.h`: wer im Untersystem was
besitzt (`unique_ptr` aus den Fabrikfunktionen, `optional` für die
Metadaten, `shared_ptr` für die gemeinsamen Daten), warum die Reihenfolge der
Member zählt und warum ein leerer `unique_ptr` zugleich das Flag „noch nicht
angelegt“ ist.

`main` zeigt dieselbe Abfrage einmal ohne Fassade (drei lokale `unique_ptr`)
und einmal mit, dazu einen Fehlerfall, in dem eine Exception aus dem
Untersystem kommt und `Table` trotzdem aufräumt.

Fragen im Seminar: Woran erkennt man in `Table`, welcher Zeiger besitzt und
welcher nur benutzt? Was ginge schief, wenn man die Member `connection` und
`resultSet` in der Deklaration vertauscht?

Zum Nachlesen nach der Diskussion: Wer in der Fassade wen besitzt.

```mermaid
flowchart LR
    subgraph T["Table"]
        direction TB
        c["connection<br/>unique_ptr"]
        s["statement<br/>unique_ptr"]
        r["resultSet<br/>unique_ptr"]
        m["resultSetMetaData<br/>optional, Wert im Objekt"]
    end
    C["db::Connection"]
    S["db::Statement"]
    R["db::ResultSet"]
    D[("db::Database")]
    c ==>|besitzt allein| C
    s ==>|besitzt allein| S
    r ==>|besitzt allein| R
    C -.->|shared_ptr| D
    S -.->|shared_ptr| D
    R -.->|shared_ptr| D
```

Dicke Pfeile sind alleiniger Besitz (`unique_ptr`), gestrichelte geteilter Besitz (`shared_ptr`). Die Metadaten liegen als Wert im `optional` innerhalb von `Table` und brauchen keinen Pfeil. Die Referenzen aus den `get`-Funktionen fehlen im Bild absichtlich: Sie besitzen nichts und ändern an keiner Lebensdauer etwas. Von den gezeichneten Membern wird `resultSetMetaData` zuerst zerstört und `connection` zuletzt, umgekehrt zur Deklaration.

## Übung

Pfad: [`exercises/01-ownership-raii`](../../exercises/01-ownership-raii/). Aufgabenstellung in
[`task.md`](../../exercises/01-ownership-raii/task.md), Startpunkt in
[`start/`](../../exercises/01-ownership-raii/start/main.cpp).

**Ausgangslage.** Eine kleine C-API für ein Messgerät, wie sie in den
Projekten vorkommt:

```cpp
Device* dev_open(const char* port, int fail_at);   // 0 bei Fehler
void    dev_close(Device* d);
int     dev_read(Device* d, uint8_t* out, std::size_t n);   // < 0 bei Fehler
```

Der Parameter `fail_at` gehört zur Simulation: `0` heißt „Gerät nicht da“,
ein Wert `k` heißt „der k-te Lesezugriff scheitert“.

Die Funktion `capture(port, file, fail_at)` öffnet das Gerät, öffnet eine
Ausgabedatei und liest in einer Schleife vier Blöcke vom Gerät in die Datei.
Sie ist im klassischen Stil geschrieben. `main` ruft sie mit vier Fällen auf
und gibt am Ende aus, wie viele Geräte und Dateien noch offen sind.

**Aufgabe, in drei Schritten:**

1. Finde nur durch Lesen den Fehlerausgang, der etwas offen lässt. Erst
   danach bauen und laufen lassen. Notiere, wie lange du gesucht hast.
2. Führe für `Device*` einen Besitzer-Typ ein: einen `unique_ptr` mit eigenem
   Deleter als Funktionsobjekt. Für die Datei genauso, mit `tracked_fclose`.
3. Schreibe `capture` so um, dass kein `dev_close` und kein `tracked_fclose`
   mehr in der Funktion steht. Die letzte Zeile der Ausgabe muss
   `offen: 0 Geraete, 0 Dateien` lauten.

Die simulierte API oben in `main.cpp` bleibt unverändert.

**Zusatz für Schnelle:**

- Füge einen vierten Fehlerausgang hinzu: `fwrite` schreibt weniger als `n`
  Bytes. Wie viele Zeilen ändern sich in der alten Fassung, wie viele in
  deiner?
- Das Gerät soll nicht über einen Zeiger, sondern über einen `int`-Deskriptor
  angesprochen werden (`int dev_open_fd(...)`, `-1` bei Fehler). Warum passt
  `unique_ptr` hier nicht mehr direkt? Schreib eine kleine eigene
  RAII-Klasse. Kopieren soll nicht möglich sein.

## Stolpersteine

**Funktionszeiger als Deleter.** `std::unique_ptr<FILE, decltype(&std::fclose)>`
funktioniert, verdoppelt aber die Größe des `unique_ptr` und erschwert das
Inlining. Der Deleter muss außerdem bei jeder Konstruktion mitgegeben
werden. Ein leeres Funktionsobjekt wie `FileCloser` kostet nichts.

**Der Deleter wird bei `nullptr` nicht aufgerufen.** Das ist gewollt: Ein
gescheitertes `fopen` braucht keine Sonderbehandlung, `if (!f) return false;`
genügt. Wer im Deleter trotzdem auf `nullptr` prüft, schadet nichts, verrät
aber, dass er dem Typ noch nicht traut.

**Fehler beim Freigeben gehen verloren.** `fclose` kann scheitern, beim
Schreiben zum Beispiel, weil der Puffer erst beim Schließen geleert wird. Der
Deleter muss den Rückgabewert verwerfen, denn er darf nicht werfen und kann
nichts zurückgeben. Wo der Fehler beim Schließen zählt, braucht es einen
expliziten Aufruf vor dem Scope-Ende (etwa `std::fclose(f.release())` mit
Auswertung des Ergebnisses). Der Destruktor bleibt das Sicherheitsnetz für
alle anderen Pfade. Das kommt in Baustein 05 wieder.

**`release()` ist nicht `reset()`.** `release()` gibt den Zeiger heraus und
entbindet den `unique_ptr` von der Verantwortung. Wer das Ergebnis nicht
weiterverarbeitet, hat ein Leck. `reset()` gibt frei.

**`get()` herausgeben heißt nicht Eigentum herausgeben.** Ein Zeiger aus
`get()` darf nicht freigegeben und nicht länger gehalten werden als der
`unique_ptr`. Wer ihn in einer Struktur speichert, hat die Frage nach dem
Besitzer wieder offen.

**Die Deklarationsreihenfolge ist die Freigabereihenfolge.** In b-cleanup
hängt nichts voneinander ab. Hängt eine Ressource von einer anderen ab (eine
Verbindung, die über ein Gerät läuft), muss die abhängige *nach* der
anderen deklariert sein. Dann wird sie zuerst freigegeben.

**Namenlose Temporäre.** Bei eigenen RAII-Klassen, vor allem für Sperren:
`Lock{m};` erzeugt ein temporäres Objekt, das am Ende der Anweisung schon
wieder zerstört ist. Die Sperre hält keine einzige Zeile lang. Richtig ist
`Lock guard{m};` oder `Lock guard(m);`: RAII-Objekte bekommen immer einen
Namen.

**Deleter mit Zustand.** Gibt der Deleter einen Puffer an einen Pool zurück
oder braucht er einen Gerätekontext, trägt er Zustand. Dann ist die Frage,
wo er nach einem Move oder einer Umwandlung in `shared_ptr` liegt, nicht
mehr trivial. Für Baustein 01 genügen zustandslose Deleter. Die Details
stehen im Konzeptheft, Abschnitt „Deleter bei Move, Kopie und Umwandlung“,
und gehören zu Baustein 03.

## Diskussionspunkte

**„Ich weiß doch, wann ich aufräumen muss.“** Wahrscheinlich ja. b-cleanup
zeigt aber nicht den ersten Autor, sondern die Änderung danach: Der neue
Fehlerzweig kopiert den Cleanup und vergisst eine Zeile, und drei von vier
Testfällen sehen korrekt aus. Frage an die Gruppe: Wer testet bei euch den
Pfad, auf dem das zweite Senden scheitert?

**„Bei uns sind Exceptions verboten.“** In keinem Beispiel dieses Bausteins
wird eine Exception geworfen. Der Destruktor läuft bei `return false`
genauso. RAII ist von Exceptions unabhängig, und das sollte früh gesagt
werden, bevor es als Gegenargument kommt.

**„Bei uns gibt es keine dynamische Allokation.“** `unique_ptr` mit eigenem
Deleter fordert selbst keinen Speicher an. Er verwaltet, was die C-API
liefert. Ein Handle aus einem statischen Pool lässt sich genauso einpacken.
Vorsicht nur bei der Umwandlung in `shared_ptr`: Die legt einen Kontrollblock
auf dem Heap an, ohne dass man es der Zeile ansieht.

**„Das kostet Performance.“** Nicht behaupten, vorführen: a-file `before` und
`after` mit `-O2` im Compiler Explorer nebeneinander. Mit zustandslosem
Deleter ist `sizeof(FilePtr) == sizeof(FILE*)`, und der erzeugte Code für den
Gutpfad ist gleich. Auch lokal prüfbar mit dem Preset `mingw-release`.

**„Wir haben Millionen Zeilen Altcode.“** Die `using`-Zeile für `FilePtr`
oder `ConnPtr` ändert an der bestehenden C-API nichts. Der Bestand bleibt,
neuer Code dagegen wird sicher. Frage an die Gruppe: Welche drei
`open`/`close`-Paare kommen in euren Projekten am häufigsten vor?

**`unique_ptr` mit Deleter oder eigene Klasse?** Ehrlich beantworten: Für
Zeiger-Handles ist `unique_ptr` kürzer. Für Nicht-Zeiger-Handles (`int`-
Deskriptor, Windows-`HANDLE` mit `INVALID_HANDLE_VALUE`) ist eine eigene
Klasse meist klarer. Teilweise Geschmackssache, und das darf man sagen.

**Warum nicht `shared_ptr`, der kann doch alles?** Kurz ansprechen, nicht
ausdiskutieren. Die Gegenfrage reicht: *Wer außer dieser einen Funktion
besitzt die Datei noch?* In beiden Beispielen ist die Antwort „niemand“. Die
ausführlichen Argumente stehen im Konzeptheft und gehören in eine eigene
Runde.

**Die Abschlussfrage für den Baustein:** Nimm eine Funktion aus deinem
Projekt, die mehr als eine Ressource beschafft. An wie vielen Stellen wird
jede davon freigegeben, und steht an allen Stellen dasselbe?
