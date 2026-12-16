---
title: "Modernes C++ — Konzepte"
subtitle: "Begleitendes Nachschlagewerk zum Seminar"
date: "Stand: Baustein 10"
lang: de
documentclass: article
papersize: a4
fontsize: 11pt
geometry: "left=3cm,right=3cm,top=2.5cm,bottom=2.5cm"
toc: true
toc-depth: 2
numbersections: true
colorlinks: true
linkcolor: black
mainfont: "DejaVu Serif"
sansfont: "DejaVu Sans"
monofont: "DejaVu Sans Mono"
---

# Zu diesem Dokument

Dieses Heft erklärt die Konzepte, die im Kurscode vorausgesetzt werden —
losgelöst vom konkreten Beispiel und ausführlicher, als es im Seminar Zeit
gibt. Es ist als Nachschlagewerk gedacht: zum Vorbereiten, zum Nachlesen
zwischen den Tagen und als Begleitmaterial.

Die Reihenfolge folgt dem Auftreten im Code, nicht der Systematik einer
Sprachreferenz. Die Konzepte dieses Stands hängen eng zusammen und bauen
aufeinander auf:

> Ownership ist die Frage. RAII ist die Antwort darauf, wie lange etwas
> lebt. Funktionsobjekte sind der Mechanismus, mit dem man Verhalten in
> einen Typ steckt. Smart Pointer sind die wichtigste Anwendung beider
> Dinge. Lambdas sind die bequeme Schreibweise für Funktionsobjekte.

Jeder Abschnitt ist gleich aufgebaut: *Worum es geht*, *Wie es funktioniert*,
*Was man wissen muss*, *Fallstricke*, *Merksatz*. Angaben wie (C++14)
bezeichnen den Standard, ab dem etwas verfügbar ist.

Das letzte Kapitel fällt aus diesem Raster: Es sammelt die häufigsten
Einwände gegen modernes C++ und prüft sie der Reihe nach — was daran stimmt,
was nicht, und woran man es selbst nachmessen kann.

Das Dokument wächst mit dem Kurs. Am Ende der Kursplanung wird es
durchgesehen und gestrafft; bis dahin ist es bewusst ausführlich.

\newpage

# Ownership

## Worum es geht

Ownership — Eigentümerschaft — ist die Antwort auf eine einzige Frage:

> Wer ist dafür verantwortlich, dass diese Ressource wieder freigegeben wird?

Entscheidend ist, was Ownership **nicht** ist: Es ist nicht Zugriff. Fünf
Stellen im Programm dürfen in dieselbe Datei schreiben, ohne sie zu
besitzen. Eigentümer ist nur die eine Stelle, die sie am Ende schließt.
Diese Trennung zwischen *benutzen dürfen* und *aufräumen müssen* ist der
Kern des Themas — und der Punkt, an dem beim Umstieg die meisten Fehler
entstehen.

## Warum das in C ein Problem ist

Ownership existiert in C-Programmen selbstverständlich auch. Sie steht nur
nirgends im Code. Sie lebt

- im Kommentar: *caller must free*
- im Namen: `create_` und `destroy_`, `acquire` und `release`
- in der Konvention des Teams
- im Kopf dessen, der das Modul vor acht Jahren geschrieben hat

Der Compiler weiß von alldem nichts. Ein `FILE*` sieht identisch aus, ob es
Eigentum bedeutet oder nicht; ein `char*` ebenso. Das ist keine
Nachlässigkeit der Entwickler, sondern eine Sprachgrenze: C hat kein Mittel,
Eigentum auszudrücken.

Daraus folgen genau die Fehlerklassen, die am teuersten sind — Lecks,
doppelte Freigabe, Zugriff nach Freigabe. Alle drei sind keine Tippfehler,
sondern Missverständnisse darüber, wem etwas gehört.

## Wie modernes C++ es löst

Ownership wandert aus dem Kommentar in den Typ. Fünf Signaturen, fünf
verschiedene Aussagen — und jede davon prüft der Compiler:

```cpp
auto nutzt(const Widget&) -> void;                 // kein Eigentum, nur Zugriff
auto nutzt(Widget*) -> void;                       // kein Eigentum, optional
auto uebernimmt(std::unique_ptr<Widget>) -> void;  // nimmt das Eigentum
auto erzeugt() -> std::unique_ptr<Widget>;         // gibt Eigentum heraus
auto geteilt() -> std::shared_ptr<Widget>;         // Eigentum wird geteilt
```

Wer ein `unique_ptr` zu kopieren versucht, bekommt einen Übersetzungsfehler
statt einer doppelten Freigabe zur Laufzeit. Die Frage „muss ich das
freigeben?" ist damit nicht mehr eine Frage an die Dokumentation, sondern an
den Compiler.

## Die vier Fragen

Jede Ressource im Programm beantwortet vier Fragen. Modernes C++ hat für
jede eine Antwort im Typsystem:

| Frage | Antwort |
|---|---|
| Wer besitzt? | der Typ, in dem die Ressource steckt |
| Wie viele besitzen? | `unique_ptr` genau einer, `shared_ptr` mehrere |
| Wie lange? | bis zum Ende des Gültigkeitsbereichs — das ist RAII |
| Wie geht Eigentum über? | durch Move |

Die letzte Zeile ist der Grund, warum `std::move` kein Optimierungstrick
ist, sondern eine Übergabeerklärung: Danach ist der bisherige Eigentümer
keiner mehr. Wer Move nur als „schnelles Kopieren" liest, hat den
eigentlichen Zweck verfehlt.

## Für den Entwurf

Die nützliche Reihenfolge beim Entwerfen ist: **erst entscheiden, wem etwas
gehört — dann ergibt sich der Typ fast von selbst.**

Wer umgekehrt beim Typ anfängt, landet bei `shared_ptr` überall, weil der
alles kann. Das ist die häufigste Fehlabzweigung beim Umstieg. Geteiltes
Eigentum ist eine Designaussage — *niemand kann vorher sagen, wer zuletzt
geht* — und keine Standardeinstellung.

Eine brauchbare Faustregel für Schnittstellen:

- Nur hineinschauen → `const T&`, oder `T*`, wenn auch nichts erlaubt ist
- Verändern, aber nicht besitzen → `T&`
- Eigentum übernehmen → `std::unique_ptr<T>` als Wertparameter
- Eigentum herausgeben → `std::unique_ptr<T>` als Rückgabewert
- Eigentum teilen → `std::shared_ptr<T>`, und nur dann

## Fallstricke

**Smart Pointer als Parameter, wo ein Verweis genügt.** Ein
`const std::shared_ptr<Widget>&` als Parameter einer Funktion, die nur
hineinschaut, ist eine Verwechslung von Zugriff und Eigentum. Richtig ist
`const Widget&`. Die Funktion wird dadurch auch für Objekte benutzbar, die
gar nicht dynamisch verwaltet werden.

**`shared_ptr` als Standardantwort.** Siehe oben. Kostet Zähler, Kontrollblock
und atomare Operationen, und lässt die Entwurfsfrage unbeantwortet.

**Eigentum ohne Typ.** Ein `new`, dessen Ergebnis nicht sofort in einen
besitzenden Typ wandert, ist eine offene Rechnung — unabhängig davon, wie
sorgfältig der Rest geschrieben ist.

**Rohzeiger verteufeln.** Das andere Extrem. Ein nicht-besitzender Zeiger
oder Verweis ist in modernem C++ völlig richtig und die billigste Lösung.
Er darf nur nichts mehr besitzen.

## Merksatz

> Ownership ist eine Entwurfsentscheidung, keine Schreibweise. In C steht
> sie im Kommentar, in modernem C++ im Typ. Zugriff ist etwas anderes als
> Eigentum — und die meisten Stellen im Programm wollen nur Zugriff.

\newpage

# RAII

## Worum es geht

RAII ist die Antwort auf die dritte der vier Ownership-Fragen: *wie lange?*
Der Name steht für *Resource Acquisition Is Initialization* — ein Name, der
seit Jahrzehnten in die Irre führt, weil er die unwichtigere Hälfte betont.
Entscheidend ist nicht, dass die Ressource im Konstruktor beschafft wird.
Entscheidend ist, dass sie im **Destruktor zuverlässig wieder freigegeben**
wird, und zwar ohne dass irgendjemand daran denken muss.

Treffender wäre *Scope-Bound Resource Management*: Die Lebensdauer einer
Ressource wird an die Lebensdauer eines Objekts gekoppelt, und die Lebensdauer
eines Objekts regelt die Sprache — nicht der Programmierer.

Ressource meint dabei alles, was beschafft und wieder abgegeben werden muss:
Speicher, Dateihandles, Sockets, Gerätezugriffe, Sperren, Datenbankverbindungen,
Einträge in einer Registry, ein gesetztes Flag, ein geänderter Zustand, der
restauriert werden soll.

## Wie es funktioniert

Die Sprache garantiert: Wenn ein Objekt mit automatischer Speicherdauer den
Gültigkeitsbereich verlässt, wird sein Destruktor aufgerufen. Immer. Bei
normalem Durchlauf, bei `return`, bei `break`, bei `throw`.

```cpp
class Lock {
public:
    explicit Lock(Mutex& m) : m_(m) { m_.lock(); }   // beschaffen
    ~Lock()                         { m_.unlock(); } // freigeben
private:
    Mutex& m_;
};

auto f(Mutex& m) -> void {
    Lock guard(m);
    if (nichts_zu_tun) return;   // entsperrt
    tue_etwas();                 // wirft womoeglich: entsperrt
}                                // regulaeres Ende: entsperrt
```

Drei Eigenschaften machen das tragfähig:

**Deterministisch.** Die Freigabe geschieht an einem exakt bestimmten Punkt
im Programmablauf, nicht irgendwann später. Das ist der zentrale Unterschied
zu Garbage Collection und der Grund, warum RAII auch für Ressourcen taugt,
die knapp sind — ein Dateihandle, das „irgendwann" geschlossen wird, ist
wertlos.

**In umgekehrter Reihenfolge.** Objekte werden in genau umgekehrter
Reihenfolge ihrer Konstruktion zerstört. Hängt Ressource B von Ressource A
ab und wurde A zuerst beschafft, ist die Reihenfolge der Freigabe
automatisch richtig.

**Vollständig, auch im Fehlerfall.** Verlässt eine Exception eine Funktion,
läuft *stack unwinding*: Für jedes vollständig konstruierte Objekt im
verlassenen Bereich wird der Destruktor aufgerufen. Das ist der Grund, warum
Exceptions und RAII zusammengehören — getrennt ist jedes von beiden ein
Problem.

## Was man wissen muss

**Rule of Zero.** Die beste Klasse hat gar keinen Destruktor. Wenn alle
Member selbst RAII-Typen sind (`std::string`, `std::vector`,
`std::unique_ptr`), erledigen deren Destruktoren die Arbeit, und die eigene
Klasse braucht weder Destruktor noch Kopier- oder Move-Operationen. Das ist
der Normalfall und das Ziel.

**Rule of Three / Five.** Wenn man doch eine Ressource direkt hält, braucht
man den Destruktor — und dann fast immer auch Kopierkonstruktor und
Kopierzuweisung (Rule of Three), seit C++11 zusätzlich Move-Konstruktor und
Move-Zuweisung (Rule of Five). Der Grund: Die compilergenerierten Versionen
kopieren das Handle, und dann geben zwei Objekte dieselbe Ressource frei.

Deshalb gilt in der Praxis: RAII-Wrapper schreibt man einmal, sorgfältig,
pro Ressourcenart. Danach benutzt man überall die Rule of Zero.

**Der Destruktor darf nicht werfen.** Seit C++11 sind Destruktoren
implizit `noexcept`. Entkommt doch eine Exception, wird `std::terminate`
gerufen — besonders fatal während des unwinding, wo bereits eine Exception
unterwegs ist. Aufräumfunktionen, die scheitern können, müssen das im
Destruktor schlucken oder eine separate `close()`-Methode anbieten, die der
Aufrufer nutzen *kann*, aber nicht *muss*.

**Was man nicht selbst schreiben muss.** Für die häufigsten Fälle gibt es
RAII bereits in der Standardbibliothek: `std::unique_ptr` und
`std::shared_ptr` für Speicher und fremde Handles, `std::vector` und
`std::string` für Puffer, `std::lock_guard` und `std::unique_lock` für
Sperren, `std::fstream` für Dateien. Eigene Wrapper braucht man für
projektspezifische und plattformspezifische Ressourcen.

## Fallstricke

**Namenlose Temporäre.** `Lock(m);` erzeugt ein temporäres Objekt, das am
Ende derselben Anweisung zerstört wird — die Sperre ist sofort wieder
aufgehoben. Richtig ist `Lock guard(m);`. Dieser Fehler ist bei Sperren
besonders tückisch, weil der Code funktioniert, solange niemand parallel
zugreift.

**Most Vexing Parse.** Der Begriff stammt von Scott Meyers („Effective
STL“, 2001, Item 6) und heißt sinngemäß „die ärgerlichste Lesart“. Gemeint
ist eine Zeile, die der Leser als Objektdefinition versteht und der
Compiler als Funktionsdeklaration. Ursache ist eine Regel, die die
Grammatik seit C++98 hat: Was sich als Deklaration lesen lässt, ist eine
Deklaration. `Lock guard(Mutex());`
deklariert deshalb eine Funktion `guard`, die einen `Lock` zurückgibt und als
Parameter eine Funktion ohne Argumente nimmt, die einen `Mutex` liefert. Ein
Objekt entsteht nicht, gesperrt wird nichts. Ebenso deklariert `Lock guard();`
eine Funktion. Die Zeile kompiliert. Der Fehler zeigt sich erst bei der
Benutzung von `guard`, mit einer schwer lesbaren Meldung, oder er zeigt sich
gar nicht. GCC warnt standardmäßig mit `-Wvexing-parse` (geprüft mit 13.3),
MSVC mit C4930 (nicht geprüft). Abhilfe seit C++11: geschweifte Klammern,
`Lock guard{m};` oder `File f{std::string{}};`, denn die lassen sich nicht
als Deklaration lesen. Vor C++11 half nur eine zusätzliche Klammer,
`Lock guard((Mutex()));`, oder eine benannte Variable für das Argument.
Geschweifte Klammern sind aber kein pauschales Rezept: Bei Typen mit
`std::initializer_list`-Konstruktor ändern sie die Bedeutung, siehe
„`{}` oder `()`“ im Kapitel Compilezeit.

**Ressourcen über `new` an einen Rohzeiger.** Sobald eine Ressource nicht an
ein Objekt gebunden ist, gelten wieder alle Regeln von C. Ein `new`, dessen
Ergebnis nicht sofort in einen RAII-Typ wandert, ist eine offene Rechnung.

**Dynamische Lebensdauer.** RAII löst nicht automatisch Fälle, in denen die
Lebensdauer nicht an einen Gültigkeitsbereich gebunden ist. Dort braucht es
Ownership-Transfer über Move oder geteiltes Eigentum über `shared_ptr` —
aber auch dann bleibt es RAII, nur mit anderem Lebensdauer-Modell.

## Merksatz

> Jede Ressource gehört einem Objekt. Wer das Objekt hat, hat die
> Verantwortung. Wer es verliert, gibt die Ressource frei. Aufräumcode
> steht genau einmal, nämlich dort, wo die Ressource entsteht.

\newpage

# Funktionsobjekte

## Worum es geht

Ein Funktionsobjekt — oft *Funktor* genannt — ist ein Objekt, das sich
aufrufen lässt wie eine Funktion. Technisch: eine Klasse, die
`operator()` überlädt.

Der Zweck ist nicht Eleganz. Der Zweck ist, **Verhalten in einen Typ zu
stecken**, statt es als Datum herumzureichen. Daraus ergeben sich zwei
Dinge, die ein Funktionszeiger nicht bieten kann: Der Compiler kennt das
Verhalten zur Übersetzungszeit und kann es inline einsetzen, und das Objekt
kann Zustand mitführen.

## Wie es funktioniert

```cpp
struct Multiplier {
    int faktor;
    auto operator()(int x) const -> int { return x * faktor; }
};

Multiplier mal3{3};
int y = mal3(7);        // 21 — sieht aus wie ein Funktionsaufruf
```

Die doppelte Klammer in der Deklaration irritiert beim ersten Lesen: Das
erste Klammerpaar gehört zum Namen des Operators, das zweite ist die
Parameterliste. `operator()` ist der einzige Operator in C++, der beliebig
viele Parameter haben darf.

Das `const` bezieht sich wie üblich auf das Objekt, nicht auf den
Rückgabewert: Der Aufruf verändert den Funktor nicht. Das sollte die
Regel sein; ein Funktor ohne Zustand ist immer `const`-aufrufbar.

## Was man wissen muss

**Zustandslose Funktoren kosten nichts.** Eine Struktur ohne Datenmember hat
zwar `sizeof >= 1`, kann aber in anderen Objekten verlustfrei untergebracht
werden (*empty base optimization*, seit C++20 auch
`[[no_unique_address]]`). Deshalb ist ein `std::unique_ptr` mit
zustandslosem Deleter genauso groß wie ein Rohzeiger.

**Der Typ trägt das Verhalten.** Das ist der entscheidende Unterschied zum
Funktionszeiger:

```cpp
// Funktor: Verhalten im Typ. Aufruf wird inline eingesetzt.
std::sort(v.begin(), v.end(), Absteigend{});

// Funktionszeiger: Verhalten als Datum. Indirekter Aufruf.
std::sort(v.begin(), v.end(), &absteigend);
```

Im ersten Fall kennt der Compiler beim Instanziieren von `std::sort` die
Vergleichsfunktion und kann sie direkt einsetzen. Im zweiten Fall steht im
Code ein Zeiger, dessen Wert er im Allgemeinen nicht kennt. Der
Geschwindigkeitsunterschied ist bei sortierintensivem Code erheblich und
ist der klassische Grund, warum `std::sort` schneller ist als `qsort` aus C.

**Zustandsbehaftete Funktoren.** Der Funktor kann Daten halten — einen
Faktor, einen Schwellwert, einen Zähler, einen Verweis auf eine Tabelle.
Damit löst er Fälle, für die man in C einen zusätzlichen `void*`-Parameter
durch alle Ebenen reichen musste.

**`std::function` ist die Alternative mit anderem Preis.** Sie kann jedes
aufrufbare Objekt mit passender Signatur aufnehmen — Funktionszeiger,
Funktor, Lambda — und ist damit ein einheitlicher Typ. Das kostet: eine
indirekte Verzweigung beim Aufruf (*type erasure*) und möglicherweise eine
Speicheranforderung, wenn der gekapselte Zustand nicht in den internen
Puffer passt. Für gespeicherte Callbacks ist sie richtig; in einer
inneren Schleife ist sie die falsche Wahl.

**Lambdas sind Funktionsobjekte.** Jedes Lambda erzeugt im Hintergrund genau
eine solche Klasse. Wer Funktoren verstanden hat, hat Lambdas verstanden —
siehe Abschnitt 4.

## Fallstricke

**Als Typparameter übergeben, nicht als Wert.** Soll das Verhalten im Typ
bleiben, muss die Schnittstelle ein Template sein:

```cpp
template <class Op> auto anwenden(int x, Op op) -> int { return op(x); }  // gut
auto anwenden(int x, std::function<int(int)> op) -> int { return op(x); } // langsamer
```

**`operator()` nicht `const`.** Wird der Funktor kopiert oder als `const`
übergeben, scheitert der Aufruf. Wenn kein Grund dagegenspricht: `const`.

**Unsichtbarer Zustand.** Ein Funktor mit veränderlichem Zustand, der an
einen Algorithmus übergeben wird, kann kopiert werden — die Standardbibliothek
darf das ausdrücklich. Ein Zähler im Funktor zählt dann möglicherweise nicht
das, was man erwartet. Zustand, auf den es ankommt, gehört hinter eine
Referenz.

## Merksatz

> Ein Funktionszeiger sagt dem Compiler: „irgendwas wird hier aufgerufen."
> Ein Funktionsobjekt sagt ihm: „genau das hier wird aufgerufen." Der
> Unterschied steht im Typ und kostet zur Laufzeit nichts.

\newpage

# Smart Pointer

## Worum es geht

Smart Pointer sind RAII für Zeiger. Sie sind das Werkzeug, mit dem die in
Abschnitt 2 beschriebene Ownership im Typ landet.

C++ kennt drei, mit klar getrennten Aufgaben:

| Typ | Bedeutung | Kosten |
|---|---|---|
| `unique_ptr` | genau ein Eigentümer | keine |
| `shared_ptr` | geteiltes Eigentum, Zählung | Zähler, Kontrollblock |
| `weak_ptr` | Beobachter ohne Eigentum | an `shared_ptr` gebunden |

Dazu der wichtigste Fall, der oft übersehen wird: **Ein Rohzeiger ist
weiterhin richtig**, wenn er kein Eigentum bedeutet. Ein `T*` oder `T&` als
Parameter, der nur hineinschaut, ist korrekter und billiger als jeder Smart
Pointer. Smart Pointer sind für Eigentum, nicht für Zugriff.

## `unique_ptr`

Der Standardfall. Exklusives Eigentum, nicht kopierbar, nur verschiebbar.

```cpp
auto p = std::make_unique<Widget>(args...);   // C++14
p->tu_was();
auto q = std::move(p);   // Eigentum wandert, p ist danach leer
// kein delete noetig
```

**Nicht kopierbar ist das Feature**, nicht die Einschränkung: Zwei
Eigentümer desselben Objekts sind genau der Fehler, den man vermeiden will.
Der Compiler lehnt die Kopie ab, und `std::move` macht die Übergabe von
Verantwortung im Code sichtbar.

**Nullkosten.** Mit dem Standard-Deleter ist `sizeof(unique_ptr<T>) ==
sizeof(T*)`. Es gibt keinen Zähler, keine Verwaltungsstruktur, keine
versteckte Indirektion. Bei aktivierter Optimierung erzeugt der Compiler
denselben Code wie ein korrekt geschriebenes `new`/`delete`-Paar.

**Eigene Deleter.** Der zweite Templateparameter ist der *Typ* des Deleters:

```cpp
struct FileCloser {
    auto operator()(FILE* f) const -> void { std::fclose(f); }
};
using FilePtr = std::unique_ptr<FILE, FileCloser>;
```

Damit wird jede C-API mit `create`/`destroy`-Paar zu einem RAII-Typ, ohne
dass man eine eigene Klasse schreibt — Sockets, Gerätehandles, Puffer aus
einem eigenen Allokator. Der Deleter wird nur aufgerufen, wenn der Zeiger
nicht null ist; ein fehlgeschlagenes `fopen` braucht daher keine
Sonderbehandlung.

Ein zustandsloser Funktor als Deleter kostet nichts. Ein Funktionszeiger als
Deleter verdoppelt dagegen die Größe des `unique_ptr` und verhindert das
Inlining:

```cpp
std::unique_ptr<FILE, int(*)(FILE*)> f(fp, &fclose);   // sizeof == 2 Zeiger
```

**Arrays.** `std::unique_ptr<T[]>` ruft `delete[]` und bietet `operator[]`.
In neuem Code ist allerdings fast immer `std::vector<T>` die bessere
Antwort.

**Nicht-Zeiger-Handles.** Für Handles, die keine Zeiger sind — ein `int` als
File Descriptor, ein `HANDLE` unter Windows — definiert der Deleter einen
Typ `pointer`, und `unique_ptr` benutzt diesen statt `T*`. Das funktioniert,
ist aber Fortgeschrittenenstoff; oft ist eine kleine eigene RAII-Klasse
klarer.

## `shared_ptr`

Geteiltes Eigentum: Das Objekt lebt, solange mindestens ein `shared_ptr`
darauf zeigt. Der letzte räumt auf.

```cpp
auto a = std::make_shared<Widget>(args...);
auto b = a;     // Zaehler jetzt 2
```

**Das kostet etwas**, und das sollte man wissen: Neben dem Objekt existiert
ein *Kontrollblock* mit zwei atomaren Zählern. Jede Kopie und jede
Zerstörung verändert einen atomaren Zähler — das ist deutlich teurer als
eine normale Zuweisung, besonders wenn mehrere Kerne denselben Zähler
anfassen. `sizeof(shared_ptr)` ist zwei Zeiger groß.

`std::make_shared` legt Objekt und Kontrollblock in einer einzigen
Speicheranforderung an, was schneller ist und besser im Cache liegt. Der
Nebeneffekt: Der Speicher des Objekts wird erst freigegeben, wenn auch der
letzte `weak_ptr` verschwunden ist. Bei großen Objekten und langlebigen
`weak_ptr`s kann getrennte Allokation besser sein.

**Die Thread-Sicherheit ist begrenzt.** Der Referenzzähler ist atomar, das
Objekt dahinter ist es nicht. Zwei Threads dürfen Kopien desselben
`shared_ptr` halten und benutzen; sie dürfen nicht ungeschützt dasselbe
Zielobjekt verändern.

**Zyklen lecken.** Zeigen zwei Objekte per `shared_ptr` aufeinander, fällt
kein Zähler je auf null. Dafür gibt es `weak_ptr`: Er nimmt nicht am
Eigentum teil und wird mit `lock()` befristet in einen `shared_ptr`
verwandelt, der leer ist, wenn das Objekt bereits weg ist. Typisch für
Rückverweise vom Kind zum Elternteil und für Beobachter-Listen.

**Wann `shared_ptr` richtig ist:** wenn die Lebensdauer wirklich geteilt ist
und sich zur Übersetzungszeit nicht sagen lässt, wer zuletzt geht. Das ist
seltener, als es im Code vieler Projekte aussieht. Der häufigste
Fehlgebrauch beim Umstieg ist, jeden Rohzeiger durch `shared_ptr` zu
ersetzen — damit hat man die Kosten eingekauft und die Designfrage nicht
beantwortet.

## Was man wissen muss

**`make_unique` und `make_shared` statt `new`.** Sie sind kürzer, nennen den
Typ nur einmal und vermeiden eine Lücke, in der eine Ressource unbeaufsichtigt
ist. In modernem Code taucht `new` praktisch nicht mehr auf.

**Rohzeiger herausgeben ist erlaubt.** `get()` liefert den Zeiger für
Aufrufe an C-APIs. Entscheidend ist, dass daraus kein Eigentum wird: Der
Empfänger darf nicht freigeben und darf den Zeiger nicht länger aufbewahren
als den Smart Pointer.

**Schnittstellen sprechen Eigentum.** Ein Parameter sagt mit seinem Typ, was
passiert:

```cpp
auto nutzt(const Widget& w) -> void;               // schaut nur hinein
auto nutzt(Widget* w) -> void;                     // optional, schaut nur hinein
auto uebernimmt(std::unique_ptr<Widget>) -> void;  // nimmt das Eigentum
auto erzeugt() -> std::unique_ptr<Widget>;         // gibt Eigentum heraus
```

Diese vier Zeilen sind in der Praxis der größte Gewinn des ganzen Themas:
Die Frage „muss ich das freigeben?" wird vom Kommentar zur Signatur.

## Fallstricke

**`shared_ptr` aus einem Rohzeiger zweimal erzeugen.** Zwei unabhängige
Kontrollblöcke, doppelte Freigabe. Ein Rohzeiger darf genau einmal einem
Smart Pointer übergeben werden.

**Zyklen.** Siehe oben. Wer `shared_ptr` in Datenstrukturen mit
Rückverweisen einsetzt, muss `weak_ptr` kennen.

**Kontrollblock als eigene Allokation.** `shared_ptr<T>(new T)` und die
Umwandlung aus `unique_ptr` legen den Kontrollblock getrennt vom Objekt an:
zwei Allokationen, bei libstdc++ (GCC 13, 64 Bit) ein Kontrollblock von 24
Bytes, gemessen über ein überschriebenes `operator new`. Viele kleine Blöcke
zwischen langlebigen Daten können einen einfachen Heap fragmentieren, wie er
auf Controllern üblich ist (First-Fit, etwa newlib oder FreeRTOS `heap_4`).
Desktop-Allocatoren mit Größenklassen vertragen das in der Regel gut.
`make_shared` (C++11) macht eine Allokation für beides, hält aber den ganzen
Block belegt, solange ein `weak_ptr` lebt, auch den Speicher des schon
zerstörten Objekts. `allocate_shared` (C++11) mit einem Pool-Allocator legt
beides in einen festen Pool.

**`unique_ptr` als Member und unvollständige Typen.** Beim Pimpl-Idiom muss
der Destruktor der umgebenden Klasse dort definiert werden, wo der gekapselte
Typ vollständig ist — sonst scheitert die Übersetzung an einer Stelle, die
nicht nach der Ursache aussieht.

**`release()` und `reset()` verwechseln.** `release()` gibt den Zeiger heraus
*und entbindet* den Smart Pointer von der Verantwortung — der Aufrufer muss
nun selbst freigeben. `reset()` gibt frei. Der falsche von beiden ist ein
Leck oder eine doppelte Freigabe.

## Merksatz

> `unique_ptr` ist der Normalfall und kostet nichts. `shared_ptr` ist eine
> Designentscheidung und kostet. Ein Rohzeiger ohne Eigentum ist weiterhin
> richtig — er darf nur nichts mehr besitzen.

\newpage

# Deleter bei Move, Kopie und Umwandlung

## Worum es geht

Ein eigener Deleter ist Teil des `unique_ptr`-Typs und gehört zum
Eigentum: Er wird zusammen mit dem Zeiger weitergegeben. Solange der
Deleter keinen Zustand hat (`FileCloser` oben), muss man darüber nicht
nachdenken. Sobald er Zustand trägt, etwa einen Gerätekontext, einen
Pool, in den der Puffer zurückgeht, oder einen Zähler, oder sobald er per
Referenz gehalten wird, muss man wissen: Wo liegt der Deleter nach einem
Move, einer Zuweisung oder einer Umwandlung in `shared_ptr`? Wem gehört
er dann, und wie lange lebt er?

Beispiele in diesem Abschnitt verwenden einen Deleter mit Zustand:

```cpp
struct PoolDeleter {
    BufferPool* pool;                        // wohin der Puffer zurueckgeht
    auto operator()(Buffer* b) const -> void { pool->give_back(b); }
};
using PoolBuffer = std::unique_ptr<Buffer, PoolDeleter>;
```

## Wie es funktioniert

**Kopie (C++11).** Copy-Konstruktor und Copy-Zuweisung von `unique_ptr`
sind gelöscht. Das gilt auch dann, wenn der Deleter selbst kopierbar ist.
Ein Deleter wird also nie durch eine Kopie des `unique_ptr` verdoppelt.

**Move-Konstruktion (C++11).** Der Zeiger wird übertragen, der Deleter mit
`std::forward<D>(u.get_deleter())` im Ziel konstruiert:

```cpp
PoolBuffer a(pool.take(), PoolDeleter{&pool});
PoolBuffer b = std::move(a);   // b: Zeiger + Deleter; a: nullptr + moved-from Deleter
```

Die Quelle hat danach einen Nullzeiger und einen Deleter im
moved-from-Zustand. Ihr Destruktor ruft den Deleter nicht auf, weil der
Zeiger null ist. Das Deleter-*Objekt* der Quelle existiert aber weiter und
wird regulär zerstört. Ist `D` ein Referenztyp, wird die Referenz kopiert:
Quelle und Ziel verweisen danach auf dasselbe Deleter-Objekt.

**Move-Zuweisung (C++11).** Der Standard beschreibt den Effekt als

```cpp
reset(u.release());
get_deleter() = std::forward<D>(u.get_deleter());
```

Die Reihenfolge ist wichtig: Die alte Ressource des Ziels wird zuerst mit dem
*alten* Deleter des Ziels freigegeben. Erst danach übernimmt das Ziel den
Deleter der Quelle. Ein Puffer geht also in den Pool zurück, aus dem er
kam.

**Umwandlung in `shared_ptr` (C++11).** `shared_ptr` hat einen Konstruktor
und einen Zuweisungsoperator, die einen `unique_ptr` per Rvalue übernehmen:

```cpp
PoolBuffer u(pool.take(), PoolDeleter{&pool});
std::shared_ptr<Buffer> s = std::move(u);   // u ist danach leer
std::shared_ptr<Buffer> t = make_pool_buffer();   // direkt aus einer Factory
```

Dabei passiert Folgendes:

- Es wird ein **Kontrollblock** angelegt, und der Deleter wird dort
  hineingelegt. Ab jetzt ist er *type-erased*: `shared_ptr<Buffer>` trägt
  `PoolDeleter` nicht mehr im Typ. Ein `shared_ptr` mit `PoolDeleter` und
  einer mit `default_delete` haben denselben Typ.
- Ist `D` ein Referenztyp `X&`, speichert `shared_ptr` kein `X`, sondern
  ein `std::reference_wrapper<X>`. Der Kontrollblock verweist dann nur auf
  einen Deleter, der woanders lebt.
- Ist der `unique_ptr` leer, entsteht ein leerer `shared_ptr` ohne
  Kontrollblock. Das gilt seit LWG 2415 (C++17). Ältere
  Standardbibliotheken konnten auch für einen Nullzeiger einen
  Kontrollblock anlegen.
- Der Konstruktor ist nur verfügbar, wenn `unique_ptr<Y, D>::pointer` in
  `T*` konvertierbar ist.

**Kopie und Zuweisung des `shared_ptr`.** Hier wird der Deleter weder
kopiert noch verschoben. Alle Kopien teilen sich den einen Deleter im
Kontrollblock, es ändert sich nur der Zähler. Der Deleter läuft genau
einmal: dann, wenn der letzte `shared_ptr` verschwindet, und zwar in dem
Thread, der diesen letzten `shared_ptr` aufgibt.

## Was man wissen muss

**Anforderungen an den Deleter.** `unique_ptr` verlangt, dass ein
Nicht-Referenz-`D` ohne Exception move-konstruierbar ist, und für die
Move-Zuweisung, dass er move-zuweisbar ist. Ein Aufruf `d(p)` darf keine
Exception werfen. Bei `shared_ptr` muss neben dem Aufruf auch der
Destruktor des Deleters nicht werfen.

**Move oder Kopie bei der Umwandlung, abhängig von der Bibliothek.**
C++11 bis C++20 beschreiben die Umwandlung als
`shared_ptr(r.release(), r.get_deleter())`. Damit wird der Deleter
*kopiert*, und ein Deleter, der sich nur verschieben lässt, kompiliert
nicht. LWG 3548 (2021, in C++23 eingeflossen) korrigiert das auf
`std::move`. Implementierungen setzen solche Korrekturen meist für alle
Sprachmodi um: In der libstdc++ von GCC 13 lässt sich ein move-only-Deleter
auch mit `-std=c++11` umwandeln (geprüft). Ab welcher GCC-Version das gilt
und wie sich MSVC verhält, ist hier nicht geprüft. Bei älteren Toolchains
muss man es ausprobieren.

**Die Umwandlung allokiert.** Der Kontrollblock wird dynamisch angelegt.
Für den Konstruktor aus `unique_ptr` gibt es keine Variante mit
Allokator. Dass Speicher angefordert wird, sieht man der Zeile
`shared_ptr<Buffer> s = std::move(u);` nicht an. Wo keine dynamische
Allokation erlaubt ist, kommt die Umwandlung nicht in Frage. Der
Konstruktor `shared_ptr(p, d, alloc)` (C++11) kann den Kontrollblock aus
einem eigenen Allokator beziehen, er übernimmt dann aber einen Rohzeiger
und einen Deleter statt eines `unique_ptr`. Kann die Allokation werfen und
tut es, bleibt der `unique_ptr` unverändert und besitzt die Ressource
weiter.

**`std::get_deleter` (C++11).** `std::get_deleter<D>(sp)` liefert einen
Zeiger auf den Deleter im Kontrollblock, aber nur dann, wenn `D` *exakt*
der gespeicherte Typ ist. Sonst kommt `nullptr` zurück. Das ist der einzige
Weg, den type-erased Deleter wiederzufinden. Der Zeiger bleibt gültig,
solange noch ein `shared_ptr` existiert, dem der Deleter gehört.

**Wo der Deleter läuft.** Beim `unique_ptr` ist das deterministisch: dort,
wo der letzte Eigentümer seinen Scope verlässt oder `reset()` aufruft.
Beim `shared_ptr` ist es der Thread, der den letzten `shared_ptr` aufgibt.
Braucht ein Deleter einen bestimmten Kontext, etwa eine gehaltene Sperre
oder den Thread, dem ein Gerät gehört, verträgt er sich mit `shared_ptr`
nur schlecht.

## Fallstricke

**Referenz-Deleter überlebt nicht.** Mit `unique_ptr<Buffer, PoolDeleter&>`
hält der Smart Pointer nur eine Referenz. Wird er in einen `shared_ptr`
umgewandelt, muss das referenzierte Deleter-Objekt *alle* `shared_ptr`- und
`weak_ptr`-Kopien überleben. Ist der Deleter eine lokale Variable, ist das
undefined behavior, das erst irgendwann später auftritt, beim Freigeben in
einem anderen Teil des Programms.

**Move-Zuweisung durch eine Referenz.** Ist `D` ein Referenztyp, geht
`get_deleter() = ...` durch die Referenz: Der Zustand des Quell-Deleters
wird in das Objekt kopiert, auf das das *Ziel* verweist. Damit hat der
Deleter eines Dritten danach einen anderen Zustand.

**Den ausgeräumten Deleter wiederbenutzen.** Nach `b = std::move(a)` hat `a`
einen Deleter im moved-from-Zustand. Ruft man danach `a.reset(p)` auf, gibt
dieser Deleter `p` frei. Bei einem zustandslosen Deleter oder einem
einfachen Zeiger als Zustand ist das harmlos. Hält der Deleter dagegen ein
`std::function` oder einen eigenen Handle, ist sein Zustand danach
unbestimmt.

**Nicht-Zeiger-Handles lassen sich nicht umwandeln.** Definiert der Deleter
einen eigenen `pointer`-Typ, etwa für einen File Descriptor oder ein
`HANDLE`, kompiliert die Umwandlung in `shared_ptr` nicht, weil dieser Typ
nicht in `T*` konvertierbar ist. Die Fehlermeldung nennt die Ursache nicht
direkt, sondern meldet eine fehlende Konvertierung.

**`get_deleter` mit dem falschen Typ.** Nach der Umwandlung aus
`unique_ptr<Buffer, PoolDeleter&>` ist der gespeicherte Typ
`std::reference_wrapper<PoolDeleter>`. `std::get_deleter<PoolDeleter>(s)`
liefert dann `nullptr`, gefunden wird der Deleter nur mit
`std::get_deleter<std::reference_wrapper<PoolDeleter>>(s)` (mit GCC 13
geprüft).

**Versteckte Allokation.** Siehe oben. Eine Factory, die `unique_ptr`
zurückgibt, ist allokationsfrei nutzbar. Wer ihr Ergebnis in einen
`shared_ptr` steckt, fordert unbemerkt Heap an.

## Merksatz

> Der Deleter gehört zum Eigentum: Er wird mit jedem Move weitergegeben und
> niemals kopiert. Bei der Umwandlung in `shared_ptr` landet er im
> Kontrollblock, wo alle Kopien ihn teilen und der Typ ihn nicht mehr
> zeigt. Wer einen Deleter per Referenz hält, ist selbst für dessen
> lifetime verantwortlich.

\newpage

# Lambdas

## Worum es geht

Ein Lambda ist die kurze Schreibweise für ein Funktionsobjekt. Der Compiler
erzeugt daraus im Hintergrund eine Klasse mit `operator()` — alles aus
Abschnitt 2 gilt unverändert.

Der praktische Gewinn: Das Verhalten steht dort, wo es gebraucht wird, statt
zwanzig Zeilen weiter oben in einer Hilfsfunktion mit einem Namen, den sich
niemand merkt.

```cpp
std::sort(v.begin(), v.end(),
          [](const Widget& a, const Widget& b) { return a.id < b.id; });
```

## Wie es funktioniert

```
[ capture ] ( parameter ) mutable noexcept -> rueckgabetyp { rumpf }
```

Parameterliste, `mutable`, `noexcept` und Rückgabetyp sind optional. Der
Rückgabetyp wird fast immer abgeleitet.

Der erzeugte Typ heißt *closure type*, ist namenlos und für jedes Lambda
verschieden — selbst zwei textgleiche Lambdas haben verschiedene Typen.
Deshalb speichert man ein Lambda mit `auto` und nicht mit einem Typnamen.

Die Capture-Liste bestimmt, was aus der Umgebung in das Objekt übernommen
wird — sie ist nichts anderes als die Memberliste der erzeugten Klasse:

| Schreibweise | Bedeutung |
|---|---|
| `[]` | nichts |
| `[x]` | `x` als Kopie |
| `[&x]` | `x` als Referenz |
| `[=]` | alles Benutzte als Kopie |
| `[&]` | alles Benutzte als Referenz |
| `[this]` | Zeiger auf das umgebende Objekt |
| `[x = std::move(y)]` | Init-Capture (C++14) |

## Was man wissen muss

**Der Aufrufoperator ist `const`.** Ohne `mutable` kann das Lambda seine
kopierten Captures nicht verändern. Mit `mutable` schon — dann verändert es
allerdings seine eigene Kopie, nicht das Original.

**Init-Capture (C++14)** erlaubt, einen Member mit beliebigem Ausdruck zu
initialisieren. Das ist der einzige Weg, etwas nur Verschiebbares in ein
Lambda zu bekommen:

```cpp
auto p = std::make_unique<Widget>();
auto f = [p = std::move(p)]() { p->tu_was(); };
```

**Generische Lambdas (C++14).** Mit `auto` als Parametertyp wird
`operator()` zu einem Template:

```cpp
auto groesser = [](const auto& a, const auto& b) { return a > b; };
```

**Ohne Capture konvertierbar zu einem Funktionszeiger.** Das ist wichtig für
C-APIs, die einen Callback erwarten:

```cpp
void (*cb)(int) = [](int x) { /* ... */ };   // geht, solange [] leer ist
```

Sobald etwas gecaptured wird, geht das nicht mehr — der Zustand müsste
schließlich irgendwo hin. Für C-Callbacks mit Kontext bleibt es beim
`void*`-Parameter der API.

**`constexpr` Lambdas (C++17)** sind, wo möglich, automatisch
`constexpr` und können in Übersetzungszeit-Berechnungen auftreten.

**Lambda ist nicht `std::function`.** Ein Lambda direkt an einen
Template-Parameter übergeben kostet nichts. Erst das Verpacken in
`std::function` bringt type erasure und mögliche Allokation mit sich. Für
kurzlebige Verwendung an Ort und Stelle also nie `std::function` nehmen.

## Fallstricke

**Hängende Referenzen — der mit Abstand häufigste Fehler.** Ein `[&]` lebt
nur so lange, wie die referenzierten Objekte leben. Wird das Lambda
gespeichert und später aufgerufen, ist das undefiniertes Verhalten:

```cpp
std::function<void()> f;
{
    int x = 42;
    f = [&]() { std::cout << x; };   // x stirbt gleich
}
f();   // undefiniertes Verhalten
```

Faustregel: `[&]` nur für Lambdas, die noch im selben Ausdruck verbraucht
werden — Algorithmen, Schleifenrümpfe. Alles, was gespeichert, in einen
Thread gegeben oder zurückgegeben wird, captured per Wert.

**`[=]` captured `this` als Zeiger, nicht als Kopie.** Benutzt das Lambda
einen Member, wird nicht der Member kopiert, sondern `this` — und das Lambda
hängt an der Lebensdauer des Objekts, obwohl „alles per Kopie" dasteht. Seit
C++17 gibt es `[*this]` für eine echte Kopie des Objekts. In C++20 ist das
implizite Capture von `this` durch `[=]` als veraltet markiert.

**Pauschale Captures verschleiern.** `[&]` und `[=]` sind bequem und machen
unsichtbar, woran das Lambda hängt. In Code, der länger lebt als eine
Zeile, lohnt es sich, einzeln aufzuzählen.

**Zu groß geratene Lambdas.** Ab etwa zehn Zeilen gewinnt eine benannte
Funktion oder ein benannter Funktor an Lesbarkeit. Lambdas sind für kurze,
lokale Dinge.

## Merksatz

> Ein Lambda ist ein Funktionsobjekt mit abgekürzter Schreibweise. Die
> Capture-Liste ist seine Memberliste — und jede Referenz darin ist ein
> Versprechen über Lebensdauer, das man einhalten muss.

\newpage

# Wertsemantik

## Worum es geht

Ein Objekt mit Wertsemantik enthält seine Daten selbst. Eine Kopie ist ein
neues, unabhängiges Objekt mit denselben Daten, eine Änderung an der Kopie
ändert das Original nicht. Das ist das Verhalten von `int`, und es ist das
Verhalten, das man von einem `struct` erwartet, solange es keine Zeiger
enthält.

Im klassischen C++ wird Wertsemantik an zwei Stellen aus Sorge um Kopien
aufgegeben. Ergebnisse werden über Out-Parameter geliefert, und Objekte
merken sich die Adresse von Daten statt der Daten. In beiden Fällen
entsteht ein Vertrag, der nicht in der Signatur steht: Der Aufrufer muss
Speicher bereitstellen und richtig vorbelegen, Ein- und Ausgabe dürfen nicht
dasselbe Objekt sein, die Daten hinter der Adresse müssen lange genug leben.
Wertsemantik ist die Fortsetzung von Ownership für Daten: Wem gehören sie,
und wie lange leben sie?

## Wie es funktioniert

**Rückgabe per Wert.** Die Funktion legt das Ergebnis selbst an und gibt es
zurück:

```cpp
auto compute_stats(const std::int16_t* samples, int n) -> Stats {
    Stats s{32767, -32768, 0, 0};
    // ...
    return s;
}
const Stats s1 = compute_stats(block, 4);
```

Ob dabei kopiert wird, regelt der Standard so:

- **Unbenanntes Objekt** (`return Stats{...};`): Seit C++17 gibt es kein
  Zwischenobjekt, das Ergebnis wird direkt im Speicher des Aufrufers
  angelegt (garantierte copy elision). Das gilt sogar für Typen, die weder
  kopierbar noch verschiebbar sind. Vor C++17 durfte der Compiler die Kopie
  weglassen, musste aber nicht. Unter diesem Namen ist es als RVO bekannt
  (return value optimization).
- **Benanntes lokales Objekt** (`return s;`): Der Compiler darf die Kopie
  weglassen, muss aber nicht. Das heißt NRVO (named return value
  optimization): Der Compiler legt `s` von vornherein im Speicher des
  Aufrufers an, dann gibt es beim `return` nichts mehr zu kopieren. Erlaubt
  seit C++98, garantiert bis heute nicht. GCC tut es in einfachen Fällen
  auch ohne Optimierung. Es scheitert typischerweise, wenn verschiedene
  Pfade verschiedene Objekte zurückgeben (`if (x) return a; return b;`),
  weil dann nicht feststeht, welches Objekt im Speicher des Aufrufers
  liegen soll. Wird die Kopie nicht
  weggelassen, wird seit C++11 verschoben, wenn der Typ das kann (siehe
  Move).
- **Parameter** (`Channel f(Channel c) { ...; return c; }`): Hier ist NRVO
  nicht möglich. Es wird verschoben oder kopiert.

**Daten per Wert im Objekt.** Ein Member `std::array<char, 32>` (C++11) statt
`const char*` macht das Objekt zum Besitzer seiner Daten. Kopieren kopiert
die Daten, die Lebensdauer der Daten ist die des Objekts.

**Übergabe.** Eingaben, die nur gelesen werden: kleine Typen per Wert, größere
per `const T&`. Die Grenze liegt bei zwei bis drei Maschinenworten, eine
genaue Zahl gibt es nicht.

## Was man wissen muss

**Rückgabe per Wert ist ein Vertrag, kein Performance-Trick.** Was der
Compiler daraus macht, hängt von der ABI ab. Unter der Microsoft-x64-ABI,
die auch MinGW-w64 benutzt, werden nur `struct`s von 1, 2, 4 oder 8 Bytes im
Register zurückgegeben. Für größere legt der Aufrufer den Speicher an und
übergibt einen versteckten Zeiger. Der erzeugte Code ähnelt dann dem eines
Out-Parameters. Der Unterschied ist, dass der Compiler den Zeiger verwaltet
und der Aufrufer keinen Vertrag mehr erfüllen muss.

**`const` beim Aufrufer.** Ein per Wert geliefertes Ergebnis kann der
Aufrufer `const` machen. Mit einem Out-Parameter geht das nicht, weil das
Objekt vor dem Aufruf existieren und veränderbar sein muss.

**Aggregat-Initialisierung prüft Vollständigkeit.** Wer das Ergebnis mit
`Channel{id, gain, offset, range}` anlegt, bekommt bei einem fehlenden
letzten Feld von GCC mit `-Wextra` eine Warnung
(`-Wmissing-field-initializers`). Fehlende Felder werden mit 0 belegt. Bei
einem Out-Parameter, der ein Feld nicht schreibt, sagt der Compiler nichts.

**Flache Kopie.** Enthält ein Objekt einen Zeiger, kopiert die Kopie den
Zeiger, nicht die Daten. Beide Objekte teilen dann die Daten, ohne es zu
wissen. Das ist kein Sonderfall, sondern das Standardverhalten jedes
`struct` mit Zeiger-Member.

## Fallstricke

**Große Werte auf kleinen Stacks.** Ein Ergebnis per Wert belegt Platz auf
dem Stack des Aufrufers, unabhängig davon, ob kopiert wird. Auf einem
Controller mit wenigen Kilobyte Task-Stack ist das eine echte Grenze.

**Referenz auf ein lokales Objekt zurückgeben.** `const Stats& f() { Stats s;
...; return s; }` gibt eine Referenz auf ein zerstörtes Objekt zurück, das
ist undefined behavior. GCC warnt standardmäßig (`-Wreturn-local-addr`),
MSVC mit C4172.

**`const` am Rückgabetyp.** `const T f();` ist eine Regel aus C++98, die
`f() = x;` verhindern sollte. Ab C++11 verhindert sie auch, dass das
Ergebnis verschoben wird: `const T&&` bindet nicht an den Move-Konstruktor
oder die Move-Zuweisung, sondern an die Kopie. Bei Typen aus Ganzzahlen wie
`Stats` ist das folgenlos, weil Move dort eine Kopie ist, und
`const Stats s = f();` legt das Ergebnis seit C++17 ohnehin direkt in `s`
an. Teuer oder unmöglich wird es bei Typen mit Ressourcen, sobald das
Ergebnis einer vorhandenen Variablen zugewiesen wird: `v = read_block();`
kopiert einen `const std::vector` elementweise, `p = acquire();` mit einem
`const std::unique_ptr` kompiliert nicht. `const` gehört an die Variable
des Aufrufers.

**Übergabe per Wert kopiert wirklich.** Bei der Rückgabe wird fast nie
kopiert, bei der Übergabe per Wert immer, wenn das Argument ein benanntes
Objekt ist. „Kopieren ist teuer“ stimmt für große Eingaben. Dort ist
`const T&` die Antwort, nicht der Out-Parameter.

## Merksatz

> Ergebnisse werden zurückgegeben, nicht hinausgereicht. Daten gehören in
> das Objekt, nicht hinter eine Adresse. Kopiert wird seltener, als man
> denkt, und wo es passiert, ist es meist billiger als der Fehler, den man
> sich mit dem Zeiger einhandelt.

\newpage

# Move-Semantik

## Worum es geht

Wertsemantik funktioniert für Daten. Für Ressourcen funktioniert sie im
klassischen C++ nicht: Ein Dateihandle, ein Geräte-Deskriptor, eine Sperre
oder ein Puffer aus einem Pool darf nicht kopiert werden, sonst geben zwei
Objekte dieselbe Ressource frei. Also wird der Typ nicht kopierbar gemacht
(C++98: privater, nicht implementierter Kopierkonstruktor). Ab da kann man
ihn nicht zurückgeben, nicht in einen Container stellen und nicht an eine
Funktion übergeben, die ihn behalten soll. Er wandert als Zeiger durchs
Programm, und wem er gehört, steht wieder im Kommentar.

Move (C++11) ist die fehlende Operation: Der Besitz geht von einem Objekt
auf ein anderes über, ohne dass die Ressource verdoppelt wird. Die
Ownership-Tabelle aus Abschnitt „Die vier Fragen“ hat dafür die Zeile *Wie
geht Eigentum über? Durch Move.* Für Daten ist Move zusätzlich eine
Optimierung: Ein `std::vector` mit einer Million Elementen wird in
konstanter Zeit verschoben. Das ist der kleinere der beiden Gründe.

## Wie es funktioniert

**rvalue-Referenzen (C++11).** `T&&` bindet an Ausdrücke, deren Wert
danach niemand mehr braucht: temporäre Objekte, Rückgabewerte, und
Ausdrücke, die ausdrücklich so markiert sind. Damit kann eine Klasse zwei
Konstruktoren anbieten, die die Überladungsauflösung auseinanderhält:

```cpp
DeviceHandle(const DeviceHandle& other);   // Kopie: other bleibt unverändert
DeviceHandle(DeviceHandle&& other);        // Move: other darf ausgeräumt werden
```

**`std::move` ist ein Cast.** `std::move(x)` ist
`static_cast<T&&>(x)` und erzeugt keinen Code. Es macht aus einem
benannten Objekt einen Ausdruck, der an `T&&` bindet. Ob dann verschoben
wird, entscheidet die Klasse: Hat sie einen Move-Konstruktor, wird er
gewählt, sonst der Kopierkonstruktor.

**Wertkategorien: lvalue, xvalue, prvalue (C++11).** Jeder Ausdruck hat
neben seinem Typ eine Wertkategorie. Sie beantwortet zwei Fragen: Bezeichnet
der Ausdruck ein Objekt mit Identität, also eines, das man an seiner Adresse
wiederfindet? Und darf man ihm die Ressourcen wegnehmen?

| Kategorie | Identität | darf verschoben werden | Beispiele |
|---|---|---|---|
| lvalue | ja | nein | `dev`, `*p`, `buf[i]`, Aufruf einer Funktion mit Rückgabe `T&` |
| xvalue | ja | ja | `std::move(dev)`, Aufruf einer Funktion mit Rückgabe `T&&` |
| prvalue | nein | ja | `42`, `DeviceHandle{}`, Aufruf einer Funktion mit Rückgabe `T` |

Oberbegriffe: *glvalue* heißt „hat Identität“ (lvalue oder xvalue),
*rvalue* heißt „darf verschoben werden“ (xvalue oder prvalue). Der xvalue
(„eXpiring value“) liegt in beiden: ein existierendes Objekt, das danach
niemand mehr braucht. Genau das erzeugt `std::move`. Aus dem lvalue `dev`
wird der xvalue `std::move(dev)`, und weil `T&&` an rvalues bindet, wählt
die Überladungsauflösung den Move-Konstruktor. Das Objekt selbst bleibt,
wo es ist, und lebt weiter.

Weitere xvalues, die einem im Alltag begegnen:

- Memberzugriff auf ein rvalue-Objekt: `std::move(frame).payload`, auch
  `make_frame().payload` (für nicht statische Datenmember, die keine
  Referenzen sind; so seit C++17, als Defect Report CWG 616 auch für
  ältere Standards).
- Indexzugriff auf ein Array, das selbst ein rvalue ist.
- Ab C++17 *temporary materialization*: Ein prvalue ist zunächst nur eine
  Vorschrift, wie ein Objekt zu initialisieren ist. Erst wenn ein Objekt
  gebraucht wird, etwa beim Binden an eine Referenz oder bei
  `DeviceHandle{}.is_open()`, entsteht ein temporäres Objekt, und der
  Ausdruck wird zum xvalue. Deshalb gibt es bei
  `DeviceHandle h = DeviceHandle{};` seit C++17 weder Kopie noch Move.

**Die beiden Move-Operationen.** Für ein Handle um einen `int`-Deskriptor:

```cpp
DeviceHandle(DeviceHandle&& other) noexcept
    : fd_(std::exchange(other.fd_, -1)) {}         // std::exchange: C++14

auto operator=(DeviceHandle&& other) noexcept -> DeviceHandle& {
    if (this != &other) {
        reset();                                   // eigenen Besitz freigeben
        fd_ = std::exchange(other.fd_, -1);
    }
    return *this;
}
```

Der Konstruktor übernimmt den Deskriptor und setzt die Quelle auf den
leeren Wert. Die Zuweisung muss zusätzlich zuerst freigeben, was das Ziel
bisher besessen hat. Der Destruktor schließt nur, wenn das Objekt nicht
leer ist.

**Wann der Compiler sie erzeugt.** Move-Konstruktor und Move-Zuweisung
werden implizit erzeugt, wenn die Klasse keinen Destruktor, keine
Kopieroperation und keine Move-Operation selbst deklariert. Sie verschieben
dann Member für Member. Für eine Klasse, die nur aus Membern wie
`std::vector`, `std::unique_ptr` oder einem eigenen Handle besteht, ist das
richtig, und sie schreibt keine der fünf Funktionen (Rule of Zero).

**Rule of Five.** Eine Klasse, die eine Ressource direkt verwaltet, braucht
Destruktor, Kopierkonstruktor, Kopierzuweisung, Move-Konstruktor und
Move-Zuweisung, jeweils geschrieben, `= default` oder `= delete` (C++11).
Ein Handle, das nicht kopiert werden darf, löscht die Kopie und schreibt
die Moves.

**Copy-and-swap.** Eine Zuweisung mit Parameter per Wert deckt Kopie und
Move ab:

```cpp
auto operator=(SampleBuffer o) noexcept -> SampleBuffer& { swap(o); return *this; }
```

Bei `b = a` wird der Parameter kopiert, bei `b = std::move(a)` verschoben.
Der alte Inhalt von `b` landet im Parameter und wird mit ihm zerstört.
Selbstzuweisung ist kein Sonderfall, und wirft die Kopie, bleibt `b`
unverändert.

**Wo ohne `std::move` verschoben wird.** Bei `return x;` mit einem lokalen
Objekt oder Parameter wird zuerst ein Move versucht, wenn die Kopie nicht
ohnehin weggelassen wird (C++11, seit CWG 1579 auch bei abweichendem
Rückgabetyp). Temporäre Objekte und Rückgabewerte sind ohnehin rvalues.
`std::move` braucht man nur für benannte Objekte, die man nicht mehr
braucht.

## Was man wissen muss

**Das verlassene Objekt lebt weiter.** Sein Destruktor läuft am Ende seines
Gültigkeitsbereichs. Es muss deshalb in einem Zustand sein, den der
Destruktor verträgt und dem man einen neuen Wert zuweisen kann. Die
Standardbibliothek sagt für ihre Typen „gültig, aber unbestimmt“, mit
Ausnahmen: Ein verlassener `std::unique_ptr` oder `std::shared_ptr` ist
garantiert leer. Bei eigenen Typen legt der Autor den Zustand fest, und für
Ressourcen-Handles sollte es „leer“ sein.

**Was einen Namen hat, ist ein lvalue.** Ein Parameter vom Typ
`DeviceHandle&&` ist im Rumpf ein lvalue, obwohl sein Typ eine
rvalue-Referenz ist. Der Typ sagt, woran der Parameter gebunden werden
konnte, die Kategorie sagt, wie man den Namen benutzen darf. Wer weiter
verschieben will, schreibt im Rumpf wieder `std::move`:

```cpp
auto attach(DeviceHandle&& h) -> void {
    handles_.push_back(h);              // kompiliert nicht: h ist ein lvalue
    handles_.push_back(std::move(h));   // xvalue: Move
}
```

In einem Template mit forwarding reference tritt `std::forward<T>(h)` an
die Stelle von `std::move` (siehe Anhang zu `std::forward` im Skript).

**Die Kategorie lässt sich sichtbar machen.** `decltype` auf einen
geklammerten Ausdruck (C++11) liefert für einen lvalue `T&`, für einen
xvalue `T&&` und für einen prvalue `T`. Im Seminar zeigt das ein
`static_assert`, ohne dass ein Programm laufen muss:

```cpp
DeviceHandle dev;
static_assert(std::is_same<decltype((dev)), DeviceHandle&>::value, "lvalue");
static_assert(std::is_same<decltype((std::move(dev))), DeviceHandle&&>::value, "xvalue");
static_assert(std::is_same<decltype((DeviceHandle{})), DeviceHandle>::value, "prvalue");
```

Die doppelten Klammern sind nötig. `decltype(dev)` ohne sie liefert den
deklarierten Typ der Variablen, nicht die Kategorie des Ausdrucks.
`std::is_same` steht in `<type_traits>`, die Kurzform `std::is_same_v`
gibt es ab C++17.

**`noexcept` entscheidet, ob Container verschieben.** `std::vector` muss
beim Wachsen die Elemente umziehen und dabei zusagen, bei einer Exception
den alten Zustand zu behalten. Das kann es nur, wenn der Move nicht wirft.
Über `std::move_if_noexcept` (C++11) wird deshalb verschoben, wenn der
Move-Konstruktor `noexcept` ist oder der Typ nicht kopierbar ist, sonst
kopiert. Das ist eine Compilezeit-Eigenschaft des Typs und gilt auch mit
`-fno-exceptions` (geprüft mit libstdc++ von GCC 13).

**Für eingebaute Typen ist Move eine Kopie.** Ein `int`, ein roher Zeiger,
ein `struct` aus beidem: Move kopiert die Bits. Insbesondere wird ein roher
Zeiger beim Move nicht auf `nullptr` gesetzt. Deshalb müssen Klassen mit
rohem Zeiger oder Deskriptor ihre Move-Operationen selbst schreiben.

**Ein `unique_ptr` verwaltet Zeiger, keine Deskriptoren.** `unique_ptr<T, D>`
verlangt, dass `D::pointer` sich wie ein Zeiger verhält (mit `nullptr`
vergleichbar und daraus konstruierbar). Für `FILE*` oder Windows-`HANDLE`
(ein `void*`) passt das. Für einen `int`-Deskriptor ist eine eigene kleine
Handle-Klasse mit den beiden Move-Operationen meist einfacher als eine
Zeiger-Hülle für `unique_ptr`.

**Parameter per Wert heißt Übernahme.** Bei einem Typ, der nur verschoben
werden kann, sagt `void attach(DeviceHandle h)`: Diese Funktion übernimmt
den Besitz. Der Aufrufer muss `std::move(h)` schreiben und sieht an der
Aufrufstelle, dass sein Objekt danach leer ist.

**Der Deleter wandert mit.** Bei einem `unique_ptr` mit Deleter mit Zustand
übernimmt das Ziel einer Move-Zuweisung auch den Deleter. Die Quelle
behält ihren. Details im Kapitel „Deleter bei Move, Kopie und Umwandlung“.

## Fallstricke

**`std::move` auf ein `const`-Objekt kopiert.** `std::move(c)` mit
`const T c` liefert `const T&&`. Das bindet nicht an den Move-Konstruktor,
aber an den Kopierkonstruktor. Kein Fehler, keine Warnung bei GCC 13 und
MSVC.

**`return std::move(x);`** verhindert bei einem lokalen Objekt die
Weglassung der Kopie und erzwingt einen Move. GCC warnt mit
`-Wpessimizing-move` (in `-Wall`) und, wo das `std::move` nur überflüssig
ist, mit `-Wredundant-move` (in `-Wextra`).
Der Grund: Weggelassen werden darf die Kopie nur, wenn `return` den
Namen eines lokalen Objekts zurückgibt (NRVO). `std::move(x)` ist kein
Name mehr, sondern ein xvalue.

**Ein selbst geschriebener Destruktor schaltet Move ab.** Wer den
Destruktor oder eine Kopieroperation deklariert, bekommt keine impliziten
Move-Operationen. Der Typ wird dann still kopiert, wo man einen Move
erwartet. Abhilfe: Moves ausdrücklich `= default` deklarieren, oder besser
den Destruktor gar nicht schreiben.

**Move-Zuweisung ohne Freigabe.** Wer in der Move-Zuweisung nur die Felder
übernimmt, verliert die Ressource, die das Ziel vorher besaß. Ein Leck, das
erst auffällt, wenn die Zuweisung auf ein nicht leeres Objekt trifft.

**Quelle nicht ausgeräumt.** Setzt der Move-Konstruktor die Quelle nicht
auf den leeren Wert, geben beide Objekte die Ressource frei. Bei
Deskriptoren ist das schlimmer als ein doppeltes `free`: Der zweite `close`
trifft einen Deskriptor, den inzwischen jemand anderes geöffnet hat.

**Nach dem Move lesen.** Was ein verlassenes Objekt enthält, hängt vom Typ
ab. Code, der danach liest, verlässt sich auf etwas, das nur zufällig
stimmt. Zuweisen und zerstören ist immer erlaubt.

**Kopierzuweisung, die erst freigibt.** Das klassische Muster „`delete[]
data_;` dann kopieren“ zerstört bei `a = a` die eigenen Daten vor dem
Kopieren und hinterlässt bei einer Exception einen hängenden Zeiger.
Copy-and-swap vermeidet beides.

## Merksatz

> Nicht kopierbar heißt nicht unbeweglich. `std::move` bewegt nichts, es
> erlaubt dem Typ, zu bewegen. Move gehört `noexcept`, die Quelle danach
> leer, und geschrieben wird es nur in der einen Klasse, die die Ressource
> hält. Alle anderen schreiben nichts.

\newpage

# Typen und Invarianten

## Worum es geht

Eine Invariante ist eine Aussage über ein Objekt, die gilt, solange es lebt:
Der Port ist konfiguriert. Die Stützstellen sind sortiert. Der Puls ist
nicht länger als die Periode. Im klassischen C++ stehen solche Aussagen im
Kommentar, und ob sie gelten, hängt davon ab, dass jeder Aufrufer die Regeln
kennt: erst `init()`, dann benutzen; dieses Feld nicht direkt ändern; den
`int` in Millisekunden übergeben.

Modernes C++ hat dafür kein neues Sprachmittel. Es benutzt die vorhandenen
konsequent: Der Konstruktor stellt die Invariante her, private Member und
`const` schützen sie, und Typen sorgen dafür, dass ungültige Werte gar nicht
erst entstehen. Das ist Objektorientierung ohne Vererbung, und es ist der
Teil der Objektorientierung, der in hardwarenahem Code am meisten bringt.

Der Zusammenhang mit Ownership: Ein RAII-Handle ist ein Typ mit der
Invariante „besitzt genau eine Ressource oder ist leer“. Was dort für
Ressourcen gilt, gilt hier für beliebige fachliche Regeln.

## Wie es funktioniert

**Der Konstruktor stellt die Invariante her.** Ein Objekt, das existiert,
ist benutzbar. Zweiphasige Initialisierung (Konstruktor, dann `init()`)
erzeugt einen Zwischenzustand, in dem das Objekt existiert, aber nicht
benutzt werden darf. Jede Methode muss ihn prüfen, oder sie verlässt sich
darauf, dass der Aufrufer `init()` nicht vergessen hat.

```cpp
enum class Baud { b9600, b115200 };      // C++11
enum class DataBits { seven, eight };

class Uart {
public:
    Uart(Baud baud, DataBits bits);      // jeder Wert gültig: kann nicht scheitern
    auto send(const char* msg) const -> void;
};
```

**Ungültige Werte unmöglich machen.** Die beste Prüfung ist die, die nicht
nötig ist. Wenn ein Parameter nur bestimmte Werte annehmen darf, wird er
ein `enum class`. Dann kann der Konstruktor nicht scheitern, und er braucht
weder Exceptions noch Rückgabewert.

**Starke Typen.** Zwei Parameter vom Typ `int` lassen sich vertauschen, und
ein `int` sagt nichts über seine Einheit. Abhilfe:

- `std::chrono::duration` (C++11) für Zeiten. Die Einheit ist Teil des
  Typs, verlustfreie Umwandlungen geschehen implizit
  (`seconds` → `milliseconds`), verlustbehaftete nur mit `duration_cast`.
  Literale wie `2s` oder `500us` gibt es seit C++14.
- Ein kleines `struct` mit einem Member und `explicit`-Konstruktor für
  Bedeutungen ohne Einheit: Kanal, Verstärkung, Adresse.

```cpp
struct Channel { explicit Channel(int v) : value(v) {} int value; };
struct Gain    { explicit Gain(int v) : value(v) {} int value; };
auto configure(Channel c, Gain g) -> void;
configure(Channel{1}, Gain{8});     // vertauscht: Compilefehler
```

**`const`-Korrektheit.** Eine Methode, die das Objekt nicht verändert, ist
`const`. Dann kann sie über `const T&` aufgerufen werden, und der Compiler
prüft, dass sie wirklich nichts verändert. Getter, die das Innere
herausgeben, liefern `const T*` oder `const T&`.

**Ändern nur über Funktionen, die die Invariante prüfen.** Eine Funktion
wie `adjust(i, value)`, die ablehnt, wenn die Sortierung verletzt würde, ist
etwas anderes als ein Setter, der jeden Wert annimmt.

**Fachliche Operationen statt eines Setters pro Feld.** Hängt eine Regel an
mehreren Feldern, kann ein einzelner Setter sie nicht prüfen. Die Regel
„Puls nicht länger als Periode“ zeigt das: Wer mit `setPeriod()` und
`setPulse()` von 10 ms/5 ms auf 4 ms/2 ms umstellen will, verletzt sie
zwischendurch, wenn er die Periode zuerst setzt. Je nach Reihenfolge lehnt
der Setter einen gültigen Endzustand ab, oder er nimmt einen ungültigen
Zwischenzustand an. Die Abhilfe ist eine Operation, die das Ganze ändert:

```cpp
using std::chrono::microseconds;               // C++11

class PwmChannel {
public:
    PwmChannel(microseconds period, microseconds pulse);
    [[nodiscard]] auto setTiming(microseconds period,   // C++17
                                 microseconds pulse) -> bool;  // prüft beide zusammen
    auto enable() -> void;
    auto disable() -> void;
private:
    microseconds period_;
    microseconds pulse_;
    bool enabled_ = false;                     // C++11
};
```

Dasselbe gilt für Zustände. `enable()` und `disable()` sagen, was
passiert, und können prüfen, ob der Übergang erlaubt ist. Ein
`setEnabled(bool)` oder gar `setState(State)` erlaubt jeden Übergang und
schiebt die Prüfung zum Aufrufer.

In der Literatur zum Domain-Driven Design heißt eine Klasse, die nur Daten
mit Gettern und Settern trägt und deren Regeln woanders stehen, *anemic
domain model* (Martin Fowler, 2003); das Gegenstück, in dem die Klasse ihre
Regeln selbst durchsetzt, *rich domain model*. Die Begriffe stammen aus der
Geschäftsanwendung, nicht aus hardwarenahem Code, die Beobachtung passt
trotzdem: Ein Setter pro Feld ist das Kennzeichen einer Klasse, die ihre
Invariante nicht kennt.

**Invariante durch Repräsentation.** Manchmal lässt sich eine Regel durch
die Wahl der gespeicherten Größe ganz erledigen: Wer den Tastgrad in Prozent
speichert und den Puls daraus berechnet, kann keinen Puls haben, der länger
als die Periode ist.

## Was man wissen muss

**Ein Konstruktor ohne Exceptions kann nicht scheitern.** Er hat keinen
Rückgabewert. Hängt die Invariante von Laufzeitwerten ab, die falsch sein
können, braucht man entweder Exceptions oder eine Fabrikfunktion, die
„vielleicht ein Objekt“ liefert (`std::optional`, C++17). Das ist das
Thema Fehlerbehandlung. Vorher lohnt immer die Frage, ob ein Typ den
Fehler ganz verhindert.

**`enum class` statt `enum` (C++11).** Die Enumeratoren sind nicht im
umgebenden Namensraum sichtbar (`Baud::b9600`), und es gibt keine implizite
Umwandlung nach `int`. Der zugrunde liegende Typ ist wählbar
(`enum class Reg : std::uint8_t`).

**`explicit`.** Ein Konstruktor mit einem Parameter ist ohne `explicit` eine
implizite Umwandlung. `Channel c = 3;` und `configure(1, 8)` kompilieren
dann wieder. Seit C++11 wirkt `explicit` auch bei Konstruktoren mit
mehreren Parametern auf die Listeninitialisierung.

**Kapselung ist für Invarianten da.** Ein Typ ohne Invariante, etwa eine
Nachricht, die über eine Schnittstelle geht, oder eine Abbildung eines
Hardware-Registers, ist ehrlicher ein `struct` mit öffentlichen Feldern.
Private Member mit Getter und Setter ohne Prüfung schützen nichts.

**Welche Regel, welches Mittel.** Ob ein Setter passt, hängt davon ab, was
geschützt werden soll:

| Lage | Mittel | Setter? |
|------|--------|---------|
| keine Invariante, reine Daten | `struct` mit öffentlichen Feldern | nein |
| Regel an einem Feld | eigener Typ (`enum class`, starker Typ), der nur gültige Werte zulässt | trivial oder überflüssig |
| Regel über mehrere Felder oder Zustandsübergänge | fachliche Operation (`setTiming`, `enable`) | nein |
| Wert soll sich nicht ändern | Werte per Konstruktor, Änderung durch neues Objekt | nein |

Die zweite Zeile verdient einen Blick: Ein Setter, der einen Bereich prüft
(`setBaud(int)` mit Liste erlaubter Werte), ist besser als keiner. Besser
noch ist ein Parametertyp, der den falschen Wert nicht zulässt. Dann hat der
Setter nichts mehr zu prüfen und kann nicht mehr scheitern. Ob er dann
überhaupt nötig ist, entscheidet wieder die Tabelle.

**Aggregate und der Standard.** Ein `struct` ohne Konstruktor, ohne private
Member und ohne virtuelle Funktionen ist ein Aggregat und lässt sich mit
`{}` initialisieren. Default member initializers (`int timeout = 100;`)
gibt es seit C++11, im Aggregat aber erst seit C++14; unter C++11 ist ein
solches `struct` kein Aggregat mehr. Designated initializers
(`Config{.baud = Baud::b9600}`) sind Standard erst ab C++20. GCC hat sie im
C++-Modus schon früher als Erweiterung akzeptiert, MSVC erst mit
`/std:c++20`. Wer mehrere Compiler bedienen muss, sollte sich unterhalb von
C++20 nicht darauf verlassen.

**Kosten.** Ein `struct` mit einem `int` wird wie ein `int` übergeben.
Geprüft für GCC 13, x86-64 Linux, `-O2`: `f(Channel, Gain)` erzeugt
denselben Code wie `f(int, int)`. `std::chrono::microseconds` hat einen
64-Bit-Zähler. Wer Speicher sparen muss, wählt den Zählertyp selbst:
`std::chrono::duration<std::int32_t, std::micro>`.

**Ein trivialer Setter kostet nichts, ein fehlender spart nichts.** Eine
Memberfunktion, die im Klassenrumpf definiert ist, ist implizit `inline`
(schon in C++98). `inline` regelt zunächst nur, dass die Definition in
mehreren Übersetzungseinheiten stehen darf. Ob der Aufruf tatsächlich
eingesetzt wird, entscheidet der Optimierer; bei einer Funktion, die nur
ein Feld zuweist, tut er das mit `-O2` bzw. `/O2` praktisch immer, bei GCC
in der Regel schon mit `-O1`. Ausnahmen, bei denen ein echter Aufruf übrig
bleibt:

- Debug-Builds (`-O0`, `/Od`): Dort wird nichts eingesetzt.
- Definition in der `.cpp`-Datei: Ohne Link-Time Optimization (`-flto`,
  `/GL` mit `/LTCG`) sieht der Aufrufer den Rumpf nicht. Über eine
  DLL-/Shared-Object-Grenze hilft auch LTO nicht.
- `virtual`, wenn über Zeiger oder Referenz aufgerufen und der Compiler den
  dynamischen Typ nicht kennt.

Performance ist also weder ein Argument für den Setter noch gegen ihn. Die
Frage ist allein, ob er eine Regel durchsetzt.

## Fallstricke

**`static_cast` in ein `enum class`.** `static_cast<Baud>(7)` kompiliert und
erzeugt einen Wert ohne Enumerator. Werte aus Registern, Dateien oder
Telegrammen vor der Umwandlung prüfen.

**`const` gilt nicht für das, worauf gezeigt wird.** Eine `const`-Methode
darf über einen Zeiger-Member das Ziel verändern. `const` schützt das
Objekt, nicht die Daten hinter seinen Zeigern.

**`const` weglassen pflanzt sich fort.** Ist eine lesende Methode nicht
`const`, kann keine Funktion, die das Objekt über `const T&` bekommt, sie
aufrufen. Wer `const` einführt, fängt bei den kleinen Klassen an.

**`mutable` als Ausrede.** `mutable` ist richtig für eine Sperre oder einen
Zwischenspeicher, die die Invariante nicht berühren. Als Mittel gegen einen
Compilefehler zerstört es die Aussage von `const`.

**Neukonfiguration über `init()`.** Wer zusätzlich zum Konstruktor ein
`init()` behält, hat wieder halbe Zustände. Neukonfiguration ist eine
Zuweisung eines neuen Objekts.

**Unveränderlich durch `const`-Member.** Wer „keine Setter“ mit
`const int period_;` umsetzt, verliert die Zuweisung: Der implizite
Zuweisungsoperator wird als gelöscht definiert, Move-Zuweisung auch. Damit
geht genau die Neukonfiguration durch Zuweisung eines neuen Objekts nicht
mehr, und der Typ taugt nur eingeschränkt für Container. Unveränderlich von
außen heißt: private Member ohne Setter, nicht `const`-Member.

**Der Setter als Reserve für später.** Das Argument „im Setter kann ich
später eine Prüfung einbauen, ohne die Aufrufer zu ändern“ stimmt für den
Quelltext. Binärkompatibel ist das nur, wenn der Setter in der `.cpp`
definiert ist. Ein Setter im Header ist in den Code der Aufrufer
eingesetzt; eine neue Prüfung wirkt erst, wenn alle neu übersetzt sind. Und
eine geänderte Darstellung ändert auch das Speicherlayout, denn die
privaten Member stehen im Header. Ohne Pimpl ist also neu zu übersetzen,
Setter hin oder her. Bei internen Klassen ist die Reserve meist nicht
nötig; bei einer stabilen Bibliotheksschnittstelle kann sie es sein, dann
aber bewusst und in der `.cpp`, und um den Preis, dass der Aufruf ohne LTO
nicht mehr eingesetzt wird.

**Neue Prüfung, alte Aufrufer.** Bekommt ein bisher trivialer Setter eine
Prüfung, hat er plötzlich einen Fehlerfall. Die Aufrufer wissen davon
nichts. Ein `void`-Setter, der stillschweigend ablehnt, ist schlimmer als
keiner; die Signatur muss sich ändern (`[[nodiscard]] bool`, C++17), und
damit sind die Aufrufer doch anzufassen.

**Rückgabewerte, die niemand prüft.** Eine Änderungsfunktion, die ablehnt,
nützt nur, wenn der Aufrufer das merkt. `[[nodiscard]]` (C++17) lässt den
Compiler warnen.

## Merksatz

> Ein Objekt, das existiert, ist gültig. Der Konstruktor stellt die
> Invariante her, `const` und private Member schützen sie, und was ein Typ
> unmöglich macht, muss niemand mehr prüfen.

\newpage

# Fehlerbehandlung

## Worum es geht

In C besteht Fehlerbehandlung zum größten Teil aus Aufräumen. Jeder
Fehlerpfad muss alles freigeben, was bis dahin belegt wurde, in der
richtigen Reihenfolge. Das bekannte Muster dafür ist `goto cleanup` mit
Sprungmarken in umgekehrter Reihenfolge des Belegens. Es ist korrekt,
solange niemand die Funktion ändert. Wer später einen Fehlerpfad einbaut,
muss wissen, was an dieser Stelle belegt ist, und das steht nirgends.

Modernes C++ trennt zwei Fragen, die in C zusammenfallen: *Wie wird der
Fehler gemeldet?* und *Wer räumt auf?* Die zweite beantwortet RAII, und zwar
unabhängig von der ersten. Ob ein Projekt Fehlercodes oder Exceptions
benutzt, ist eine Randbedingung. Der Gewinn, kein Aufräumcode mehr in den
Fehlerpfaden, ist auf beiden Wegen derselbe.

## Wie es funktioniert

**Aufräumen in Destruktoren.** Jede Ressource gehört einem Objekt: die
Sperre einem `BusLock`, das Gerät einem `Device`, der Puffer einem
`unique_ptr` mit Deleter. Destruktoren laufen in umgekehrter Reihenfolge
des Anlegens, auf jedem Weg aus dem Gültigkeitsbereich. Jeder Fehlerpfad
ist dann ein schlichtes `return`:

```cpp
auto read_block(int addr) -> ReadResult {
    BusLock lock;
    Device dev(addr);
    if (!dev.valid()) return {ReadError::no_device, 0};
    PoolBuffer buf = take_buffer();
    if (!buf) return {ReadError::no_buffer, 0};
    // ...
}
```

**Fehlercodes.** Der Fehler wird als `enum class` (C++11) zurückgegeben,
zusammen mit dem Wert in einem kleinen `struct`. Der Aufrufer prüft mit
`if`. `[[nodiscard]]` (C++17) lässt den Compiler warnen, wenn der
Rückgabewert verworfen wird.

**Exceptions.** Der Fehler wird mit `throw` gemeldet und an einer Stelle
weiter oben mit `catch` behandelt. Dazwischen werden beim Stack Unwinding
alle Objekte zerstört, deren Gültigkeitsbereich verlassen wird. Die
Funktion selbst enthält nur noch den Gutfall und die Prüfungen.

**Erst rechnen, dann festschreiben.** Eine Operation, die mehrere Dinge
ändert und unterwegs scheitern kann, erledigt alles, was scheitern kann,
bevor sie den Zustand anfasst. Zwei Formen: Ist jede Änderung für sich
prüfbar, prüft man erst alle und wendet dann alle an, ohne Kopie. Hängt die
Prüfung vom Ergebnis ab (eine Summe, eine Reihenfolge) oder kann das
Anwenden selbst scheitern, arbeitet man an einer Kopie und übernimmt sie am
Ende mit einem Schritt, der nicht scheitern kann, typischerweise `swap`
(`noexcept`). Scheitert vorher etwas, ist das Original in beiden Fällen
unverändert.

**Transaktionen als RAII-Objekt.** Für Vorgänge, die bestätigt werden
müssen (Flash schreiben, Konfiguration übernehmen), gibt es ein Objekt, das
im Konstruktor beginnt, mit `commit()` bestätigt wird und im Destruktor
abbricht, wenn niemand bestätigt hat.

**Fabrikfunktion statt scheiternder Konstruktor.** Ohne Exceptions kann ein
Konstruktor keinen Fehler melden. Hängt die Invariante von Laufzeitbedingungen
ab, wird der Konstruktor privat, und eine statische Funktion prüft vorher
und liefert ein `std::optional<T>` (C++17), das leer ist, wenn es nicht
geht.

## Was man wissen muss

**Wo geprüft wird, entscheidet über die Trennung.** Exceptions sollen den
Ablauf von der Fehlerbehandlung trennen. Das gelingt nur, wenn die Fehler
an einer Stelle erkannt werden: in der untersten Schicht, die eine
C-Funktion aufruft, also in der RAII-Hülle. Wirft dort der Konstruktor oder
die Methode, enthalten die Funktionen darüber nur noch Ablauf. Wer
stattdessen in jeder Anwendungsfunktion `if (fd < 0) throw ...;` schreibt,
hat die Fehlercodes nur umbenannt. Ebenso gehört ein `catch` dorthin, wo
jemand entscheiden kann, was zu tun ist, und nicht um jeden einzelnen
Aufruf. Der Gewinn gegenüber Fehlercodes wächst mit der Zahl der Ebenen,
die einen Fehler sonst nur durchreichen würden.

**Ausnahmesicherheit gilt auch ohne Exceptions.** Die Stufen beschreiben,
was nach einem Fehler gilt, gleich wie er gemeldet wurde:

| Stufe | Zusage |
|---|---|
| keine | Zustand undefiniert, Ressourcen evtl. verloren |
| Grundgarantie | nichts verloren, Invarianten intakt, Zustand kann sich geändert haben |
| starke Garantie | geklappt oder unverändert |
| `noexcept` | scheitert nie |

**Destruktoren sind `noexcept` (C++11).** Implizit, wenn nichts anderes
angegeben ist. Wirft ein Destruktor trotzdem, wird `std::terminate`
aufgerufen. Eine Freigabe, die scheitern kann, braucht deshalb eine eigene
Funktion (`close()`, `commit()`), die den Fehler melden kann. Der
Destruktor ist nur das Sicherheitsnetz.

**Ein Konstruktor, der wirft, hat keinen Destruktoraufruf.** Das Objekt
hat nie existiert. Zerstört werden nur die Member, die schon fertig
konstruiert waren. Deshalb jede Ressource in ein eigenes Member-Objekt.

**`-fno-exceptions`.** Mit ausgeschalteten Exceptions (GCC, Clang; bei MSVC
ohne `/EHsc`) beenden Bibliotheksfunktionen, die sonst werfen würden, das
Programm: `vector::at` außerhalb der Grenzen, `optional::value` auf einem
leeren `optional`, `new` ohne Speicher. Wer ohne Exceptions arbeitet, prüft
vorher.

**Kosten von Exceptions.** Bei den verbreiteten tabellenbasierten
Implementierungen kostet der Gutfall wenig bis nichts, das Werfen viel, und
der Code wird größer. Gemessen an einem kleinen Beispiel (GCC 13.3, Linux,
`-O2`, dynamisch gelinkt): 2,4 KB Code mit Fehlercodes, 4,4 KB mit
Exceptions. Statisch gelinkt auf einem Controller kommt die
Exception-Laufzeit dazu.

**`std::optional` verliert den Grund.** Wer wissen muss, warum es nicht
ging, nimmt ein `struct` aus Fehler und Wert, `std::variant` (C++17) oder
`std::expected` (C++23).

## Fallstricke

**Nachträglich eingebaute Fehlerpfade im C-Stil.** Der häufigste Grund für
Lecks in `goto cleanup`-Code. Mit RAII gibt es diese Fehlerquelle nicht.

**Festschreiben im Destruktor.** Ein Destruktor läuft auch auf
Fehlerpfaden. Wer dort `commit` aufruft, schreibt halbe Daten fest. Im
Destruktor wird abgebrochen, bestätigt wird ausdrücklich.

**Unbehandelte Exceptions.** Ob vor `std::terminate` der Stack abgebaut
wird, ist implementierungsabhängig. Wer auf das Aufräumen angewiesen ist,
fängt in `main`.

**Fehlercodes verwerfen.** Ein nicht geprüfter Rückgabewert ist ein
verlorener Fehler. `[[nodiscard]]` an Funktionen, deren Ergebnis man prüfen
muss.

**Halbe Änderungen.** Eine Schleife, die Einträge einzeln ändert und bei
einem Fehler abbricht, hinterlässt einen Zustand, den es fachlich nie geben
sollte. An einer Kopie arbeiten oder erst alles prüfen, dann alles ändern.

## Merksatz

> Wie ein Fehler gemeldet wird, ist eine Randbedingung des Projekts. Wer
> aufräumt, nicht: Das tun die Destruktoren, auf jedem Weg. Was bestätigt
> werden muss, wird ausdrücklich bestätigt, und was nicht bestätigt wurde,
> bricht der Destruktor ab.

\newpage

# Compilezeit

## Worum es geht

In C ist der Präprozessor das Werkzeug für alles, was zur Übersetzungszeit
feststehen soll: Konstanten, kleine Berechnungen, generischer Code. Er
ersetzt Text, bevor der Compiler etwas sieht. Ein Makro hat deshalb keinen
Typ, keinen Gültigkeitsbereich, keine eigenen Klammern und keine
Auswertungsregel: Ein Argument, das zweimal im Ersatztext steht, wird
zweimal ausgewertet. Generischer Code ohne Präprozessor läuft über `void*`
und eine Elementgröße, und dann weiß der Compiler nicht mehr, was in einem
Puffer steht.

Modernes C++ holt diese Dinge in die Sprache: `constexpr` für Konstanten
und Berechnungen, `static_assert` für Prüfungen, Templates für generischen
Code. Dazu kommen `auto` und die Initialisierung mit `{}` als Schutz vor
stillen Umwandlungen. Was zur Übersetzungszeit feststeht, wird dann auch
zur Übersetzungszeit geprüft.

## Wie es funktioniert

**`constexpr`-Variablen (C++11).** Eine Konstante mit Typ, deren Wert zur
Compilezeit feststeht. Sie kann überall stehen, wo eine Compilezeitkonstante
verlangt ist: Arraygröße, Template-Argument, `static_assert`.

```cpp
constexpr std::size_t header_size = 4;
constexpr std::size_t frame_size = header_size + 60;
unsigned char ring[2 * frame_size];          // 128, nicht 68
```

**`constexpr`-Funktionen.** Eine Funktion, die zur Compilezeit ausgewertet
werden *kann*, wenn ihre Argumente dort bekannt sind. Mit Laufzeitargumenten
läuft sie wie jede andere Funktion. In C++11 darf der Rumpf nur ein `return`
enthalten, ab C++14 auch Schleifen, Verzweigungen und lokale Variablen.

**`constexpr`-Memberfunktionen und Literaltypen (C++11).** Auch
Memberfunktionen und Konstruktoren können `constexpr` sein. Damit lassen
sich eigene Typen zur Compilezeit anlegen und benutzen, etwa die
Beschreibung eines Bitfelds in einem Steuerregister:

```cpp
// C++11: ein einziges return, Rekursion statt Schleife
constexpr auto low_mask(unsigned width) -> std::uint32_t {
    return width == 0 ? 0u : (low_mask(width - 1) << 1) | 1u;
}

struct BitField {
    unsigned shift;
    unsigned width;
    constexpr auto mask() const -> std::uint32_t {
        return low_mask(width) << shift;
    }
    constexpr auto insert(std::uint32_t reg, std::uint32_t value) const
        -> std::uint32_t {
        return (reg & ~mask()) | ((value << shift) & mask());
    }
};

constexpr BitField baud_sel{4, 3};                 // Bits 6..4
static_assert(baud_sel.mask() == 0x70u, "Maske falsch");
```

Ein Typ, dessen Objekte zur Compilezeit existieren dürfen, heißt
*Literaltyp*. Das sind skalare Typen, Referenzen, Arrays von Literaltypen
und Klassen, die drei Bedingungen erfüllen: ein trivialer Destruktor
(bis C++17), mindestens ein `constexpr`-Konstruktor, der kein Kopier- oder
Move-Konstruktor ist (oder die Klasse ist ein Aggregat wie `BitField`),
und nur Member und Basisklassen, die selbst Literaltypen sind. Parameter
und Rückgabetyp einer `constexpr`-Funktion müssen Literaltypen sein. Ab
C++14 zählt `void` dazu, ab C++17 auch der Typ eines Lambdas.

**Was „zur Compilezeit ausgewertet“ heißt.** Der Compiler führt den Rumpf
mit einem eingebauten Interpreter aus und prüft dabei jede Operation
gegen den Standard. Er tut das zwingend nur in Kontexten, die eine
Konstante verlangen: Initialisierung einer `constexpr`-Variablen,
`static_assert`, Arraygröße, Template-Argument, `case`-Marke, Wert eines
Enumerators, `alignas`. Überall sonst ist der Aufruf ein normaler
Funktionsaufruf. Der Optimierer darf ihn trotzdem vorausberechnen, aber
dann ohne die Prüfungen.

**Prüfen ohne Exceptions.** Ein Zweig, der zur Compilezeit nicht
erreicht wird, darf Dinge enthalten, die dort verboten sind. Das nutzt
man für Argumentprüfungen in Umgebungen ohne Exceptions: Im Fehlerzweig
steht ein Aufruf einer gewöhnlichen Funktion.

```cpp
// nicht constexpr: Fehlerbehandlung zur Laufzeit
auto config_fault(const char* why) -> void;

constexpr auto divisor(std::uint32_t clk, std::uint32_t baud)
    -> std::uint32_t {
    return baud == 0 ? (config_fault("baud == 0"), 0u)
                     : (clk + baud / 2) / baud;
}
constexpr auto uart0_div = divisor(16000000u, 115200u);   // 139
// constexpr auto bad = divisor(16000000u, 0u);         // Compilefehler
```

Zur Compilezeit wird aus `baud == 0` ein Übersetzungsfehler, weil der
Interpreter auf eine Funktion trifft, die er nicht ausführen darf. Zur
Laufzeit läuft die Fehlerbehandlung. Das geht ab C++11 und auch mit
`-fno-exceptions`. Wo Exceptions erlaubt sind, steht im Fehlerzweig
üblicherweise ein `throw`.

**`static_assert` (C++11).** Eine Prüfung, die die Übersetzung abbricht,
wenn sie nicht hält. Annahmen, die vorher im Kommentar standen („passt in
ein 16-Bit-Register“, „Frame passt in einen DMA-Block“), werden so zu
Fehlern beim Bauen.

**Templates.** Ein Klassen- oder Funktionstemplate ist ein Bauplan, aus dem
der Compiler für jede Kombination von Argumenten eine eigene Klasse oder
Funktion erzeugt. Template-Argumente können Typen sein oder Werte zur
Compilezeit:

```cpp
template <typename T, std::size_t N>
class RingBuffer {
    std::array<T, N> data_{};        // Speicher im Objekt, kein Heap
    // ...
};
RingBuffer<std::int16_t, 8> raw;     // eigene Klasse für int16_t und 8
```

**`auto` (C++11).** Der Typ der Variablen ist der Typ des
Initialisierungsausdrucks. Es wird nichts umgewandelt.

**Initialisierung mit `{}` (C++11).** Verlustbehaftete Umwandlungen
(Verengung) sind verboten: `std::uint16_t x{70000};` und `int p{0.29 * 100};`
sind nach dem Standard fehlerhaft.

## Was man wissen muss

**Arithmetik findet mindestens in `int` statt.** Typen kleiner als `int`
werden vor jeder Rechnung zu `int` erweitert (integral promotion).
`uint8_t + uint16_t` ist ein `int`. Abgeschnitten wird erst bei der
Zuweisung an einen kleineren Typ. `auto` vermeidet diese Zuweisung.

**Gemischte Vorzeichen.** Wird ein `int` mit einem `unsigned` verglichen
oder verrechnet, wird der `int` in `unsigned` umgewandelt. `-1 < 3u` ist
falsch. GCC warnt mit `-Wsign-compare` (in `-Wall`). C++20 hat
`std::cmp_less` und Verwandte.

**Verengung: Fehler oder Warnung.** GCC behandelt Verengung in `{}` bei
Konstanten als Fehler, bei Laufzeitwerten als Warnung (`-Wnarrowing`,
standardmäßig an), mit `-pedantic-errors` als Fehler.

**`{}` oder `()`.** Mit `{}` sieht jede Initialisierung gleich aus:
Variable, Member in der Initialisierungsliste, Temporärobjekt. Verengung
meldet der Compiler, und `Device dev{};` ist ein Objekt, während
`Device dev();` eine Funktion deklariert (Most Vexing Parse, siehe Kapitel
RAII, Fallstricke). Die
Ausnahme sind Typen mit einem Konstruktor, der eine
`std::initializer_list` nimmt, vor allem Container: `std::vector<int>
v{3};` ist ein Element mit Wert 3, `v(3)` sind drei Elemente mit Wert 0. Der
Kurscode schreibt deshalb `{}` überall außer bei Containern. Bei alten
Toolchains: `auto x{1};` war vor N3922 eine `std::initializer_list<int>`
(seit C++17 ein `int`, GCC ab 5 auch in älteren Modi), und Referenz-Member
mit `{}` banden in C++11 ein temporäres Objekt (Core Issue 1288, behoben in
C++14).

**Konstanten in Headern.** Eine `constexpr`-Variable im Namensraum hat
interne Bindung: Jede Übersetzungseinheit hat ihre eigene. Wer genau ein
Objekt will, schreibt ab C++17 `inline constexpr`.

**Was ein Template kostet.** Jede Instanz ist eigener Code. Der ist
typspezifisch und oft kleiner als eine generische Fassung mit `memcpy` und
Laufzeitgröße, bei vielen Instanzen großer Funktionen kann er aber
insgesamt größer sein. Messen, nicht vermuten.

**Forwarding references.** In einem Template ist `T&&` mit abgeleitetem `T`
keine rvalue-Referenz, sondern bindet an alles. Um ein solches Argument so
weiterzugeben, wie es hereinkam, gibt es `std::forward<T>(arg)` (C++11): ein
bedingter Cast, der nur dann einen rvalue erzeugt, wenn das Argument ein
rvalue war. `std::move` castet immer.

**Was im Rumpf erlaubt ist: C++11, C++14, C++17.** Die Regeln für
`constexpr`-Funktionen haben sich mit jedem Standard geändert. Der
größte Schritt war C++14 (N3652, „Relaxing constraints on constexpr
functions“).

| | C++11 | C++14 | C++17 |
|----------|-----------|-------------|-----------|
| Rumpf | ein `return`, dazu `static_assert`, `typedef`, `using` | beliebige Anweisungen bis auf die Ausnahmen unten | wie C++14 |
| Verzweigung, Wiederholung | nur `?:` und Rekursion | `if`, `switch`, Schleifen, mehrere `return` | wie C++14, dazu `if constexpr` |
| lokale Variablen | keine | Literaltyp, initialisiert, nicht `static` oder `thread_local` | wie C++14 |
| Objekte verändern | nein | ja, wenn ihre Lebensdauer in derselben Auswertung begonnen hat | wie C++14 |
| Rückgabetyp `void` | nein | ja | ja |
| Memberfunktion implizit `const` | ja | nein | nein |
| Konstruktor | Rumpf leer, alle Member initialisiert | Rumpf mit Anweisungen, alle Member initialisiert | wie C++14 |
| Lambda | nicht in konstanten Ausdrücken | nicht in konstanten Ausdrücken | implizit `constexpr`, wenn die Regeln erfüllt sind |

In allen drei Standards verboten sind `goto`, `try`-Blöcke, `asm`,
`virtual`, `new` und `delete` sowie lokale Objekte mit eigenem Destruktor.
In C++14 und C++17 ist der Rumpf damit durch eine Liste von Verboten
beschrieben, in C++11 durch eine Liste dessen, was erlaubt ist.
C++20 lockert weiter (`virtual`, `try`,
uninitialisierte Variablen, `new` und `delete`, wenn alles in derselben
Auswertung wieder freigegeben wird, `std::vector` und `std::string`,
`consteval`, `std::is_constant_evaluated`). Das ist hier nur zur
Einordnung erwähnt.

**C++11-Stil und C++14-Stil.** Dieselbe Funktion, einmal als Rekursion
mit einem `return`, einmal als Schleife:

```cpp
// C++11
constexpr auto low_mask(unsigned width) -> std::uint32_t {
    return width == 0 ? 0u : (low_mask(width - 1) << 1) | 1u;
}

// ab C++14
constexpr auto low_mask14(unsigned width) -> std::uint32_t {
    std::uint32_t m = 0;
    for (unsigned i = 0; i < width; ++i) m = (m << 1) | 1u;
    return m;
}
```

Wer im Compiler-Zoo noch C++11-Toolchains hat, schreibt gemeinsamen Code
im C++11-Stil. Die Rekursion ist dabei kein Laufzeitproblem: Zur
Laufzeit wird sie wie jede Rekursion behandelt, zur Compilezeit gilt
eine Tiefengrenze (GCC: `-fconstexpr-depth`, Voreinstellung 512; MSVC:
`/constexpr:depth`). Schleifen haben ebenfalls Grenzen (GCC:
`-fconstexpr-loop-limit`, Voreinstellung 262144 Durchläufe;
`-fconstexpr-ops-limit` für die Gesamtzahl der Operationen; MSVC:
`/constexpr:steps`).

**Die Standardbibliothek zieht nach, eine Version später.** Was in einer
`constexpr`-Funktion aufgerufen wird, muss selbst `constexpr` sein. Die
Bibliothek ist dabei der Sprache jeweils hinterhergelaufen:

| Ab | in konstanten Ausdrücken nutzbar (Auswahl) |
|------|------------------------------------------------------|
| C++11 | `std::numeric_limits<T>::max()` und Verwandte, `std::array::size()`, Konstruktoren von `std::pair`, `std::chrono::duration`-Konstruktoren und `count()` |
| C++14 | `std::min`, `std::max`, `std::minmax`; lesender Zugriff auf `std::array` (`operator[] const`, `front`, `back`); `std::initializer_list` |
| C++17 | schreibender Zugriff auf `std::array` und seine Iteratoren; `std::string_view` und `std::char_traits`; `std::size`, `std::data`, `std::empty`; `std::addressof` |
| erst C++20 | die Algorithmen (`std::fill`, `std::copy`, `std::find`, `std::sort` …), `std::swap`, `std::accumulate` |

Bis C++17 schreibt man deshalb in `constexpr`-Funktionen Schleifen von
Hand, auch dort, wo man zur Laufzeit einen Algorithmus nähme.

**Welcher Compiler was kann.** Nach den Übersichten auf cppreference und
bei Microsoft: GCC kann `constexpr` nach C++11 ab 4.6/4.7, die
C++14-Regeln ab GCC 5, `constexpr`-Lambdas und `if constexpr` ab GCC 7.
MSVC kann C++11-`constexpr` ab Visual Studio 2015 (19.0), die
C++14-Regeln ab Visual Studio 2017 (19.10), `constexpr`-Lambdas und
`if constexpr` ab Visual Studio 2017 15.3 (19.11) mit `/std:c++17`. Bei
Hersteller-Toolchains für Mikrocontroller entscheidet die zugrunde
liegende GCC-Version, nicht das Erscheinungsjahr der IDE.

**Standard im Code abfragen.** Das Makro `__cpp_constexpr` sagt, welche
Regeln gelten: `200704` für C++11, `201304` für C++14, `201603` für
C++17 (mit `constexpr`-Lambdas). `__cplusplus` ist bei MSVC ohne die
Option `/Zc:__cplusplus` immer `199711L` und taugt dort nicht für diese
Unterscheidung.

**`constexpr` gehört zur Schnittstelle.** Wer eine Funktion `constexpr`
macht, erlaubt Aufrufern, sie in `static_assert` und Arraygrößen zu
verwenden. Nimmt man das später zurück, bricht deren Code. Die
Definition muss außerdem überall sichtbar sein, wo zur Compilezeit
ausgewertet wird: `constexpr`-Funktionen sind implizit `inline` und
stehen im Header, nicht in einer `.cpp`-Datei.

**RAII-Typen sind keine Literaltypen.** Bis C++17 darf ein Literaltyp
keinen selbstgeschriebenen Destruktor haben. Ein Dateihandle, eine Sperre
oder ein Socket-Wrapper aus dem Kapitel RAII kann deshalb nie ein
`constexpr`-Objekt sein. Das ist kein Mangel: Ressourcen gibt es erst zur
Laufzeit. Zur Compilezeit stehen Beschreibungen, also Adressen,
Bitfelder, Teiler, Tabellen.

## Fallstricke

**Klammern in Makros.** `#define FRAME_SIZE 4 + 60` ergibt mit
`2 * FRAME_SIZE` den Wert 68. Klammern helfen dagegen, aber nicht gegen
doppelte Auswertung.

**Doppelte Auswertung.** `MAX(read_sensor(), 15)` ruft `read_sensor` zweimal
auf. `SQUARE(i++)` ändert `i` zweimal ohne festgelegte Reihenfolge, das ist
undefined behavior.

**`auto` übernimmt den Typ, nicht die Absicht.** `auto i = v.size() - 1;`
ist unsigned, eine Schleife `for (; i >= 0; --i)` endet nie. `auto b =
bits[3];` ist bei `std::vector<bool>` ein Proxy. `auto s = "text";` ist
`const char*`.

**Gleitkomma nach Ganzzahl schneidet ab.** `0.29 * 100` ist in `double`
knapp unter 29, `int p = 0.29 * 100;` ergibt 28. Runden ist eine
Entscheidung und gehört mit `std::lround` (C++11) in den Code.

**`constexpr` heißt nicht „wird zur Compilezeit berechnet“.** Nur wenn das
Ergebnis in einem Kontext gebraucht wird, der eine Konstante verlangt.
Wer es erzwingen will, weist an eine `constexpr`-Variable zu.

**Aus C++11 nach C++14: das implizite `const` fällt weg.** In C++11 ist
eine `constexpr`-Memberfunktion automatisch `const`, ab C++14 nicht mehr.
Code, der unter C++11 baut, bricht beim Umstellen des Standards:

```cpp
struct Regs {
    unsigned d[4];
    // in C++11 implizit const, ab C++14 nicht mehr
    constexpr auto get(int i) -> unsigned { return d[i]; }
};
constexpr Regs r{{1, 2, 3, 4}};
static_assert(r.get(1) == 2, "");   // C++11 ok, ab C++14: Fehler,
                                    // get() ist nicht mehr const
```

Abhilfe: `const` immer ausschreiben. Dann bedeutet der Code in allen
Standards dasselbe.

**C++14 erlaubt Schleifen, aber `std::array` noch nicht beschreiben.**
`table[i] = c;` mit einem `std::array` in einer `constexpr`-Funktion ist
in C++14 ein Fehler, weil der nicht-konstante `operator[]` erst in C++17
`constexpr` wurde. Unter C++14 hilft eine eigene Struktur mit einem
C-Array als Member.

**`static constexpr`-Member und der Linker (C++11/14).** Ein
`static constexpr`-Datenmember ist bis C++14 nur deklariert, nicht
definiert. Solange man nur seinen Wert benutzt, fällt das nicht auf.
Bindet man ihn an eine Referenz, etwa mit `std::min(n,
Uart::fifo_depth)` (Parameter `const T&`), braucht es eine Definition,
sonst meldet der Linker `undefined reference`. Mit GCC 13 tritt das im
Debug-Build auf, mit `-O2` oft nicht, weil der Aufruf weg-optimiert wird.
Abhilfe: in genau einer `.cpp` `constexpr std::size_t
Uart::fifo_depth;` definieren. Ab C++17 sind `static constexpr`-Member
implizit `inline`, und das Problem verschwindet.

**GCC rechnet mehr als der Standard erlaubt.** GCC akzeptiert
`constexpr double r = std::sqrt(2.0);`, auch mit `-pedantic-errors`, weil
viele Funktionen aus `<cmath>` bei GCC eingebaute Funktionen sind. Nach
Standard ist das bis C++23 nicht erlaubt, und MSVC lehnt es ab. Was mit
GCC baut, ist also noch nicht portabel. Die MSVC-Gegenprobe findet das.

**Eine `constexpr`-Funktion, die nie konstant sein kann, baut trotzdem.**
`constexpr auto log_and_return(int x) -> int { return std::printf("x"),
x; }` ist nach C++11 bis C++20 fehlerhaft („ill-formed, no diagnostic
required“), GCC 13 übersetzt es aber ohne Meldung, auch mit
`-Winvalid-constexpr`. Der Fehler kommt erst, wenn jemand die Funktion in
einem konstanten Ausdruck aufruft. Daraus folgt eine Regel: Jede
`constexpr`-Funktion bekommt mindestens ein `static_assert`, das sie
aufruft. Das ist ein Test, der beim Übersetzen läuft. Bei Templates gilt
dasselbe noch stärker: Eine Instanz, die die Regeln nicht erfüllt, ist
still eine gewöhnliche Funktion.

**Undefined behavior wird nur zur Compilezeit zum Fehler.** `scale(3000)`
mit `x * 1000000` in `int` läuft über. In `constexpr int a =
scale(3000);` meldet GCC `overflow in constant expression`, ein Zugriff
hinter das Ende eines Arrays wird ebenso gemeldet. Derselbe Aufruf mit
einem Laufzeitargument ist undefined behavior ohne jede Meldung. Das
`static_assert` aus dem vorigen Punkt prüft deshalb auch auf undefined
behavior, aber nur für die Argumente, die darin stehen.

**Uninitialisierte lokale Variablen.** `int r; r = x;` ist in einer
`constexpr`-Funktion bis C++17 ein Fehler, auch wenn `r` vor dem Lesen
einen Wert bekommt. `int r = 0;` schreiben. Bei Konstruktoren gilt
dasselbe für Member: Jeder Member muss initialisiert werden, sonst ist
der Konstruktor nicht `constexpr`.

**Keine `static`-Variablen im Rumpf.** Eine Tabelle oder ein Zähler als
`static` innerhalb der Funktion ist bis C++20 verboten. Die Tabelle wird
eine `constexpr`-Variable außerhalb, ein Zähler hat in einer
`constexpr`-Funktion nichts verloren.

**Verwendet vor der Definition.** Eine `constexpr`-Funktion, die nur
deklariert ist, kann noch nicht ausgewertet werden. `constexpr int n =
frame_len(60);` vor der Definition von `frame_len` ist ein Fehler, auch
wenn die Definition drei Zeilen später kommt.

**`const` ist nicht `constexpr`.** `const int n = 8;` ist aus
historischen Gründen (C++98) in konstanten Ausdrücken nutzbar,
`const double d = 8.0;` nicht, und `const int m = read_config();` auch
nicht. Wer eine Compilezeitkonstante meint, schreibt `constexpr`, dann
meldet der Compiler, wenn es keine ist.

**`constexpr` bei Zeigern gilt für den Zeiger.** `constexpr int* p =
&y;` ist ein konstanter Zeiger auf ein veränderliches `int`, also
`int* const`. Für einen Zeiger auf Konstantes: `constexpr const char*
name = "uart0";`.

**Gleitkomma zur Compilezeit muss nicht gleich Laufzeit sein.** Der
Standard garantiert nicht, dass eine Gleitkommarechnung beim Übersetzen
dasselbe Ergebnis liefert wie auf dem Zielsystem. Beim Cross-Compilieren
für eine FPU mit anderen Einstellungen oder mit `-ffast-math` kann das
letzte Bit abweichen. Für Registerwerte und Tabellen ist
Ganzzahlarithmetik die sichere Wahl.

## Merksatz

> Was zur Übersetzungszeit feststeht, gehört in die Sprache und nicht in
> den Präprozessor: `constexpr` statt `#define`, `static_assert` statt
> Kommentar, Template statt `void*`. Dann kann der Compiler prüfen, was
> vorher nur gehofft wurde.

> Eine `constexpr`-Funktion ist ein Angebot an den Compiler, kein Befehl.
> Erst ein `static_assert` macht daraus eine Prüfung. Was im Rumpf stehen
> darf, bestimmt der Standard, mit dem der älteste Compiler im Zoo
> übersetzt.

\newpage

# Absicht ausdrücken

## Worum es geht

Eine Indexschleife beschreibt einen Ablauf: Zähler anlegen, Grenze prüfen,
hochzählen, zugreifen. Was die Schleife bewirken soll, steht nicht da.
Der Leser muss es aus dem Ablauf ableiten und dabei prüfen, ob Startwert,
Grenze, Schrittweite und Abbruch stimmen. Fehler sitzen fast immer an
diesen vier Stellen, und sie zeigen sich selten dort, wo sie entstehen.

Dasselbe gilt für Parameter. Ein Zeiger und eine Länge gehören zusammen,
aber das weiß nur der Autor. Der Compiler sieht zwei unabhängige Werte, und
wer den Zeiger verschiebt, muss daran denken, die Länge anzupassen. Ein
C-Array als Parameter ist ein Zeiger, seine Größe ist weg.

Modernes C++ gibt den häufigen Fällen Namen und Typen: Algorithmen für das,
was Schleifen tun, `std::array` für Arrays mit fester Größe und Sichten für
Zeiger plus Länge. Keins davon allokiert. Die Idiome laufen deshalb auch in
Umgebungen ohne Heap, und sie laufen auf vorhandenen Datenstrukturen, ohne
dass man sie durch Standardcontainer ersetzt.

## Wie es funktioniert

**Algorithmen (C++98, viele erweitert in C++11).** Ein Algorithmus aus
`<algorithm>` oder `<numeric>` arbeitet auf einem Bereich, der durch zwei
Iteratoren angegeben wird: den Anfang und die Stelle *hinter* dem letzten
Element. Ein Zeiger ist ein Iterator, ein Array ist also ohne Umbau ein
Bereich. Die Bedingung oder Operation wird als Funktionsobjekt übergeben,
meist als Lambda (C++11).

```cpp
const auto above = std::count_if(first, last,
                                 [limit](std::int16_t v) { return v > limit; });
const auto it = std::find(first, last, saturated);   // last, wenn keiner
```

Die wichtigsten für den Alltag:

| Frage | Algorithmus | Ab |
|---|---|---|
| Wie viele erfüllen …? | `count_if` | C++98 |
| Wo ist das erste, das …? | `find`, `find_if` | C++98 |
| Erfüllen alle / eins / keins …? | `all_of`, `any_of`, `none_of` | C++11 |
| Kleinstes, größtes? | `min_element`, `max_element`, `minmax_element` | C++98 / C++11 |
| Summe, Faltung | `accumulate` | C++98 |
| Ist es sortiert? | `is_sorted` | C++11 |
| Bestimmte entfernen | `remove_if` | C++98 |
| Kopieren, die … | `copy_if` | C++11 |
| Jedes umwandeln | `transform` | C++98 |

**Range-based for (C++11).** Wo kein Algorithmus passt, läuft
`for (const auto& e : bereich)` über alle Elemente ohne Index. Grenze,
Schrittweite und Abbruch kann man dann nicht mehr falsch schreiben.

**`std::array<T, N>` (C++11).** Ein C-Array in einer Struktur. Gleiche
Größe, gleiches Layout, kein Heap. Die Größe ist Teil des Typs und geht als
Parameter nicht verloren. `std::array` kann man kopieren, zuweisen und
vergleichen, `size()`, `begin()`, `end()`, `fill()` und `data()` gibt es
dazu.

**`std::string_view` (C++17).** Zeiger und Länge auf eine Zeichenfolge, als
ein Wert. Erzeugt aus einem String-Literal, einem `std::string` oder einem
Zeiger mit Länge. `substr`, `find`, Vergleich mit `==` arbeiten ohne Kopie.
Eine `string_view` besitzt nichts und muss nicht nullterminiert sein.

**Span.** Dasselbe für beliebige Elementtypen: Zeiger und Anzahl als ein
Wert, mit `first(n)`, `last(n)` und `subspan(off)` für Teilbereiche, die
ihre Länge selbst ableiten. `std::span` gibt es erst ab C++20. Für C++11
bis C++17 schreibt man eine kleine eigene Klasse mit denselben Namen (im
Kurs `span.hpp`, rund 30 Zeilen) oder nimmt `gsl::span` aus der Guidelines
Support Library.

```cpp
auto checksum_ok(Span<const std::uint8_t> frame) -> bool {
    const auto body = frame.subspan(header);          // Zeiger und Länge
    const auto payload = body.first(body.size() - 1); // gemeinsam angepasst
    // ...
}
```

**Zahlen aus Text: `std::from_chars` (C++17).** Liest eine Zahl aus einem
Zeichenbereich, wirft nicht, allokiert nicht, ist unabhängig von der
Locale und meldet über das Ergebnis, ob gelesen wurde und bis wohin. Das
ersetzt `atoi`, das Fehler nicht meldet, und `strtol`, das einen
nullterminierten String braucht.

## Was man wissen muss

**Der Bereich ist halboffen.** `[first, last)`: `first` zeigt auf das erste
Element, `last` hinter das letzte. Ein leerer Bereich ist `first == last`.
Algorithmen, die etwas suchen, geben `last` zurück, wenn sie nichts finden.

**Algorithmen ändern keine Containergröße.** Sie sehen nur Iteratoren,
keinen Container. `remove_if` kann deshalb nichts entfernen, nur
verschieben: Die behaltenen Elemente stehen danach vorn, in ihrer
Reihenfolge, und der Rückgabewert ist das neue Ende. Bei einem
`std::vector` folgt `erase(neues_ende, end())`, bei einem Array merkt man
sich das neue Ende.

**Was allokiert und was nicht.** Ohne Heap nutzbar: `std::array`,
`std::string_view`, eine Span, `std::optional` (C++17), fast alle
Algorithmen, Lambdas. Allokieren können: `stable_sort`,
`stable_partition`, `inplace_merge` (sie holen sich Zusatzspeicher, wenn
sie ihn bekommen, und arbeiten sonst langsamer), die parallelen Fassungen
der Algorithmen (C++17), `std::function`, alle Container außer `array`.

**Was ein Algorithmus kostet.** Mit Optimierung übersetzt der Compiler
einen Algorithmus mit Lambda typischerweise in dieselbe Schleife, die man
von Hand geschrieben hätte. Gemessen im Kurs mit GCC 13.3, `-O2`:
`count_if` mit Lambda und die Indexschleife ergeben dieselbe innere
Schleife. Das gilt nicht für `-O0`, und es gilt nicht automatisch für jeden
Compiler. Nachprüfen im Compiler Explorer.

**Sichten sind Parameter, keine Mitglieder.** `string_view` und eine Span
eignen sich als Parameter und als lokale Variable für die Dauer eines
Aufrufs. Als Klassenmitglied oder Rückgabewert brauchen sie eine Antwort
auf die Frage, wem der Speicher gehört und wie lange er lebt (siehe
Ownership).

## Fallstricke

**Dangling Sichten.** `std::string_view sv = std::string("abc");`
kompiliert, und `sv` zeigt danach auf freigegebenen Speicher. Dasselbe gilt
für eine Span auf einen lokalen Puffer, die eine Funktion zurückgibt.

**`data()` ist nicht nullterminiert.** Eine `string_view` an
`printf("%s")`, `strcmp`, `atoi` oder eine C-API zu geben, die eine Null
erwartet, liest über das Ende hinaus. Für `printf` gibt es `%.*s` mit
Länge.

**Hinter dem neuen Ende lesen.** Nach `remove_if` stehen zwischen neuem
Ende und `end()` Elemente in gültigem, aber unbestimmtem Zustand. Wer dort
weiterzählt, zählt Reste.

**Ergebnis ohne Prüfung dereferenzieren.** `*std::min_element(first, last)`
bei leerem Bereich, `*std::find(...)` ohne Treffer: undefined behavior.

**`sizeof` auf einem Array-Parameter.** `void f(char buf[64])` ist
`void f(char* buf)`, `sizeof(buf)` ist die Größe eines Zeigers. GCC warnt
(`-Wsizeof-array-argument`, standardmäßig an).

**Der Startwert von `accumulate` bestimmt den Typ.** `std::accumulate(b, e,
0)` rechnet in `int`, auch bei `double`-Elementen. `0.0`, `0u` oder
`std::int64_t{0}` sagen, was gemeint ist.

**Rückwärts suchen.** Es gibt kein `find_last_if` in C++17. Rückwärts heißt
`find_if` über `std::reverse_iterator`, und `base()` zeigt ein Element
hinter den Treffer. Wo das unleserlich wird, ist eine Schleife vertretbar.

## Merksatz

> Eine Schleife sagt, wie gelaufen wird, ein Algorithmus sagt, was
> herauskommt. Zeiger und Länge sind ein Wert: `std::array`, `string_view`
> und Span tragen die Größe mit, und keins davon braucht den Heap.

\newpage

# Undefined Behavior und Werkzeuge

## Worum es geht

Der Standard teilt Programme nicht in „funktioniert“ und „stürzt ab“,
sondern in solche mit festgelegter Bedeutung und solche ohne. Ein Programm
mit undefined behavior hat keine Bedeutung. Der Compiler darf annehmen,
dass es nicht vorkommt, und auf dieser Annahme optimieren. Das Ergebnis
ist kein Absturz, sondern Code, der etwas anderes tut als der Quelltext zu
sagen scheint, und zwar abhängig von Compiler, Version und
Optimierungsstufe.

Für Entwickler, die ihren Code im Disassembler des Debug-Builds geprüft
haben, ist das die unangenehmste Erkenntnis des Kurses: Dort sieht man die
Optimierungen nicht, die den Fehler sichtbar machen.

## Wie es funktioniert

**Signed overflow.** Läuft eine Rechnung mit `int`, `long` oder einem
anderen vorzeichenbehafteten Typ über, ist das undefined behavior. Der
Compiler rechnet deshalb so, als gäbe es keinen Überlauf: `a + b < a` ist
für ihn dasselbe wie `b < 0`. Eine Überlaufprüfung nach der Addition fällt
damit weg. Richtig ist, vorher zu prüfen:

```cpp
if (len > std::numeric_limits<int>::max() - total) return false;
total += len;
```

`unsigned` ist anders: Überlauf ist dort definiert und rechnet modulo 2^n.

**Strict aliasing.** Auf ein Objekt darf nur über seinen eigenen Typ (oder
dessen vorzeichenbehaftete oder -lose Variante) zugegriffen werden, oder
über `char`, `unsigned char` und `std::byte` (C++17). Ein `float*` und ein
`uint32_t*` zeigen für den Compiler deshalb nie auf dasselbe Objekt. Nach
einem Schreibzugriff über `float*` muss er einen `uint32_t` nicht neu
laden. Bits eines Typs als anderen Typ liest man mit `std::memcpy` (bei
`-O2` ein einziger Befehl) oder ab C++20 mit `std::bit_cast`.

**Lifetime.** Ein Temporärobjekt lebt bis zum Ende des vollständigen
Ausdrucks. Bindet man es direkt an eine `const&`, lebt es so lange wie die
Referenz, aber nicht, wenn es durch eine Funktion hindurchgereicht wird:

```cpp
const int& hi = upper(read_limits());     // Objekt stirbt am Zeilenende
const int& m  = std::max(cfg().limit, 25); // ebenso
```

Danach ist jeder Zugriff über die Referenz undefined behavior. Im
Debug-Build steht der alte Wert oft noch im Speicher.

**Werkzeuge.** Drei Arten, jede findet etwas anderes:

| Werkzeug | Findet | Kosten |
|---|---|---|
| Warnungen (`-Wall -Wextra`, `/W4`) | manches zur Übersetzungszeit, etwa `-Wdangling-reference` (GCC 13) | keine |
| UBSan (`-fsanitize=undefined`) | signed overflow, Shifts, Bereichsfehler, zur Laufzeit | langsamer, nur getestete Pfade |
| ASan (`-fsanitize=address`, MSVC `/fsanitize=address`) | Zugriffe außerhalb, use-after-free, use-after-scope | etwa doppelte Laufzeit, mehr Speicher |
| Compiler Explorer | was der Compiler wirklich erzeugt | keine |

**Wie ein Sanitizer arbeitet.** Ein Sanitizer ist keine statische Analyse.
Der Compiler baut zusätzliche Prüfungen in den erzeugten Code ein, und eine
Laufzeitbibliothek wertet sie aus. Gemeldet wird ein Fehler in dem Moment,
in dem er im laufenden Programm passiert, mit Datei, Zeile und Stacktrace.
ASan nennt bei einem Speicherfehler zusätzlich, wo der Speicher angelegt
und wo er freigegeben wurde. AddressSanitizer führt dazu Buch über jeden
Speicherbereich (shadow memory) und legt um Puffer gesperrte Zonen;
UndefinedBehaviorSanitizer setzt vor jede verdächtige Operation eine
Prüfung, etwa vor jede Addition mit `int`.

Die drei für den Kurs wichtigen, mit den Schaltern für GCC und Clang:

- **AddressSanitizer** (`-fsanitize=address`, GCC ab 4.8): Zugriffe
  außerhalb von Heap-, Stack- und globalen Puffern, use-after-free, double
  free, use-after-scope, unter Linux auch Speicherlecks. Etwa doppelte
  Laufzeit, deutlich mehr Speicher.
- **UndefinedBehaviorSanitizer** (`-fsanitize=undefined`, GCC ab 4.9):
  signed overflow, zu weite Shifts, Division durch null,
  Null-Dereferenzierung, falsch ausgerichtete Zugriffe, ungültige Werte in
  `bool` und `enum`, Bereichsfehler bei Arrays mit bekannter Größe. Kostet
  wenig.
- **ThreadSanitizer** (`-fsanitize=thread`): data races, siehe Kapitel
  Nebenläufigkeit. Nur Linux und macOS, nicht zusammen mit ASan.

**Wie man ihn verwendet.** Der Schalter gehört an Compile- und Linkschritt,
dazu Debug-Informationen und Framepointer für lesbare Stacktraces:

```
g++ -std=c++17 -g -O1 -fno-omit-frame-pointer \
    -fsanitize=address,undefined -fno-sanitize-recover=all \
    main.cpp -o main
./main
```

Danach laufen die Tests oder das Programm wie immer. ASan bricht beim ersten
Fehler ab. UBSan meldet ohne `-fno-sanitize-recover` nur und läuft weiter;
in CI ist der Abbruch das Richtige, sonst geht die Meldung im Log unter. In
CMake trägt man die Schalter in ein eigenes Preset ein (im Kurs
`mingw-ubsan` und `msvc-asan`), nicht in den normalen Build.

Für hardwarenahen Code heißt das: Die Logik wird für den Host übersetzt und
dort mit Sanitizern getestet. Auf dem Target laufen sie in der Regel nicht,
und ins ausgelieferte Programm gehören sie nie.

## Was man wissen muss

**Debug und Release sind zwei Programme.** Wer mit `-O0` testet und mit
`-O2` ausliefert, hat das ausgelieferte Programm nicht getestet. Mindestens
ein Testlauf gehört auf die Auslieferungsstufe.

**Ein Test, der durchläuft, beweist nichts.** Ob undefined behavior sich
zeigt, hängt von Kleinigkeiten ab: Dieselbe Überlaufprüfung kann als freie
Funktion richtig und als Methode falsch übersetzt werden, je nachdem, ob
der Compiler Konstanten ausrechnet oder die Annahme nutzt.

**Sanitizer unter Windows.** MinGW-GCC liefert weder ASan noch eine
UBSan-Laufzeit mit. Was geht, ist UBSan im Trap-Modus
(`-fsanitize=undefined -fsanitize-undefined-trap-on-error`): Das Programm
bricht mit einer ungültigen Instruktion ab, ohne Meldung, und der Debugger
zeigt die Stelle. MSVC hat `/fsanitize=address` (seit Visual Studio 2019
16.9), nicht zusammen mit `/RTC1`, und braucht zur Laufzeit
`clang_rt.asan_dynamic-x86_64.dll` aus dem Compilerverzeichnis im PATH.
UBSan und TSan gibt es bei MSVC nicht. Vollständig verfügbar sind
Sanitizer nur unter Linux, auch in WSL, mit GCC oder Clang.

**Strict aliasing findet kein Werkzeug zuverlässig.** UBSan und ASan nicht,
`-Wall` nicht. GCC warnt mit `-Wstrict-aliasing=2` an manchen Stellen.
Hier hilft nur die Regel.

**Abschalten ist eine Projektentscheidung.** `-fwrapv` (Überlauf rechnet
modulo 2^n) und `-fno-strict-aliasing` machen das Verhalten für GCC
vorhersagbar. Der Code bleibt nach Standard fehlerhaft und verhält sich mit
einem anderen Compiler anders.

**Was moderne Konstrukte kosten.** Bei `-O2` erzeugen `unique_ptr` mit
zustandslosem Deleter, `std::array`, Algorithmen mit Lambdas, starke Typen
und `memcpy` zum Umdeuten denselben Code wie die klassische Fassung (im
Kurs nachgemessen mit GCC 13.3). Bei `-O0` nicht.

## Fallstricke

**MSVC als Gegenbeweis.** MSVC nutzt viele dieser Annahmen weniger
aggressiv. Dass ein Programm mit MSVC richtig rechnet, sagt nichts darüber,
ob es korrekt ist.

**Unions zum Umdeuten.** In C erlaubt, in C++ nach Standard nicht. GCC
garantiert es als Erweiterung. Portabel ist `memcpy`.

**`uint16_t` ist nicht sicher vor signed overflow.** Arithmetik mit Typen
kleiner als `int` findet in `int` statt. `uint16_t a = 65535; a * a` läuft
in `int` über.

**Sanitizer prüfen nur, was läuft.** Ein Fehlerpfad, den kein Test
erreicht, bleibt unentdeckt.

**Referenz zurückgeben, „damit nichts kopiert wird“.** Für `int`, Zeiger
und kleine Strukturen ist die Rückgabe per Wert nicht teurer, oft billiger,
und hat kein Lebensdauerproblem.

## Merksatz

> Undefined behavior heißt nicht „macht etwas Unerwartetes“, sondern „hat
> keine Bedeutung“. Was im Debug-Build funktioniert, ist nicht geprüft.
> Prüfen, bevor man rechnet; umdeuten mit `memcpy`; Werte statt Referenzen
> auf Kurzlebiges. Und die Kosten im erzeugten Code nachsehen, nicht
> vermuten.

\newpage

# Nebenläufigkeit im Überblick

## Worum es geht

C++98 kannte keine Threads. Der Standard beschrieb ein Programm, das eine
Anweisung nach der anderen ausführt. Wer trotzdem nebenläufig programmiert
hat, tat das gegen eine Betriebssystem-API wie pthread, Win32 oder die
Funktionen eines RTOS, und verließ sich darauf, dass Compiler und Prozessor
„schon das Richtige tun“. Was ein Thread von den Schreibzugriffen eines
anderen sieht, war nirgends geregelt.

C++11 hat das geändert. Es gibt ein Speichermodell, das genau diese Frage
beantwortet, und eine Bibliothek: `std::thread`, `std::mutex`,
`std::lock_guard`, `std::unique_lock`, `std::condition_variable`,
`std::atomic`, `std::async` und `std::future`. Dieses Kapitel ist ein
Überblick über die drei Gedanken, die man dafür braucht. Das Speichermodell
im Einzelnen und lock-freie Verfahren gehören nicht hierher.

## Wie es funktioniert

**Eine Sperre ist eine Ressource.** Ein gesperrter Mutex ist wie eine
offene Datei: Wer ihn sperrt, muss ihn wieder freigeben, auf jedem Weg aus
der Funktion. `std::lock_guard` (C++11) sperrt im Konstruktor und gibt im
Destruktor frei. Das ist RAII, genau wie bei `unique_ptr` und Dateihandles:

```cpp
class EventLog {
public:
    auto add(int value) -> bool {
        std::lock_guard<std::mutex> lock{m_};
        if (value < 0) return false;    // Sperre wird trotzdem freigegeben
        entries_[count_ % entries_.size()] = value;
        ++count_;
        return true;
    }
private:
    std::mutex m_;                      // schuetzt alles darunter
    std::array<int, 16> entries_{};
    std::size_t count_{0};
};
```

Wichtiger als `lock_guard` selbst ist, wo der Mutex steht: als Member
neben den Daten, die er schützt. Von außen kommt niemand an die Daten,
ohne durch eine Methode zu gehen, die sperrt. Welche Sperre welche Daten
schützt, steht damit nicht mehr im Kommentar, sondern in der Klasse. Das
ist der Gedanke aus „Typen und Invarianten“, angewendet auf
Nebenläufigkeit.

**Ein data race ist undefined behavior.** Seit C++11 gilt: Greifen zwei
Threads ohne Synchronisation auf dieselbe Speicherstelle zu, und mindestens
einer schreibt, hat das Programm undefined behavior. Synchronisation heißt
dabei: Mutex, Atomic, `join` oder eine der anderen Stellen, die der
Standard dafür vorsieht. Die Folgen sind dieselben wie im Kapitel
„Undefined Behavior und Werkzeuge“. Der Compiler darf annehmen, dass es
kein data race gibt, und darf deshalb Lesezugriffe aus Schleifen
herausziehen, Schreibzugriffe zusammenfassen oder eine Warteschleife, die
auf einen anderen Thread wartet, ganz streichen.

Das beste Mittel gegen ein data race ist, nichts zu teilen. Ein Thread,
der in seiner eigenen Variablen zählt und das Ergebnis einmal abgibt,
braucht keine Synchronisation pro Messwert. Nach `join` sieht der
aufrufende Thread alles, was der eingesammelte Thread geschrieben hat.

**Ein Thread ist eine Ressource.** Wer einen Thread startet, besitzt ihn
und muss ihn einsammeln (`join`). Bei pthread ist ein vergessenes
`pthread_join` ein Leck. `std::thread` (C++11) macht daraus einen lauten
Fehler: Wird ein `std::thread` zerstört, der noch nicht eingesammelt oder
abgetrennt ist, ruft sein Destruktor `std::terminate`. Damit ein Fehlerpfad
den Thread trotzdem einsammelt, gehört er einem Objekt, dessen Destruktor
`join` aufruft. C++20 bringt das als `std::jthread`. In C++11 bis 17
schreibt man die Klasse selbst; sie ist wenige Zeilen lang und nur
verschiebbar.

## Was man wissen muss

**Die Bausteine und ihr Standard.** `std::thread`, `std::mutex`,
`std::recursive_mutex`, `std::timed_mutex`, `std::lock_guard`,
`std::unique_lock`, `std::lock`, `std::condition_variable`, `std::atomic`,
`std::async`, `std::future` und `std::promise` gibt es seit C++11.
`std::shared_timed_mutex` kam mit C++14, `std::shared_mutex` (Lese-
Schreib-Sperre), `std::scoped_lock` und
`std::atomic<T>::is_always_lock_free` mit C++17. `std::jthread`,
`std::stop_token`, `std::latch`, `std::barrier`, `std::counting_semaphore`
und `std::atomic::wait` sind C++20.

**`lock_guard`, `unique_lock`, `scoped_lock`.** `lock_guard` kann nur
sperren und freigeben, und das reicht meistens. `unique_lock` kann
zusätzlich vorher freigeben, mit Zeitablauf sperren und die Sperre
weitergeben; `condition_variable::wait` braucht es. `scoped_lock` sperrt
mehrere Mutexe auf einmal in einer Reihenfolge, die keinen Deadlock
erzeugt. In C++11 und C++14 erledigt das `std::lock` zusammen mit
`lock_guard` und `std::adopt_lock`.

**`volatile` ist keine Synchronisation.** In C und C++ heißt `volatile`:
Jeder Zugriff findet statt, so wie er im Code steht. Das braucht man für
Hardware-Register und für Variablen, die ein Signal-Handler schreibt. Es
macht `++` nicht unteilbar, und es sagt nichts darüber, wann ein anderer
Kern einen Schreibzugriff sieht.

**`std::atomic` ist der Ersatz für `volatile`-Flags.** Ein Stop-Flag, das
ein Thread setzt und ein anderer liest, ist ein `std::atomic<bool>`. Für
einen gemeinsamen Zähler ist es korrekt, aber nicht billig: Zwei Threads,
die abwechselnd dieselbe atomare Variable erhöhen, kämpfen um dieselbe
Cache-Zeile. Getrennte Zähler, die am Ende addiert werden, sind um ein
Vielfaches schneller.

**`std::thread` braucht ein Betriebssystem.** Auf einem Controller ohne
Betriebssystem gibt es `<thread>` und `<mutex>` in der Regel nicht. Auf
einem RTOS hängt es davon ab, ob die Toolchain eine Anbindung mitbringt.
Mit MinGW-GCC hängt es vom Thread-Modell der Toolchain ab: Die
„posix“-Variante hat `std::thread` seit Langem, die „win32“-Variante nach
meinem Kenntnisstand erst ab GCC 13. Die Denkweise gilt ohne Bibliothek
genauso: Eine eigene RAII-Klasse um den RTOS-Mutex ist zehn Zeilen lang.

**Ohne Exceptions.** Der Konstruktor von `std::thread` und `lock()` von
`std::mutex` melden Fehler über `std::system_error`. Mit `-fno-exceptions`
endet das Programm in diesem Fall. Ein Thread, der nicht startet, ist in
den meisten Programmen ohnehin ein fataler Fehler.

## Fallstricke

**Der namenlose `lock_guard`.** `std::lock_guard<std::mutex>{m_};` ohne
Variablennamen erzeugt ein temporäres Objekt, das am Ende der Zeile
freigibt. Der Rest des Blocks ist ungeschützt.

**Der rekursive Aufruf.** Eine gesperrte Methode ruft eine andere, die
denselben `std::mutex` sperrt: undefined behavior, meist ein Deadlock.
Abhilfe ist eine private Methode, die die Sperre voraussetzt, statt
`std::recursive_mutex`.

**`detach`.** Ein abgetrennter Thread läuft weiter, niemand weiß, wann er
fertig ist, und die Daten, auf die er zugreift, können vorher sterben.
`detach` ist fast nie die richtige Antwort auf `std::terminate`.

**Der Test, der durchläuft.** Ein data race fällt nicht bei jedem Lauf
auf. Auf einem Rechner mit einem Kern oft gar nicht. ThreadSanitizer
(`-fsanitize=thread`) findet data races zuverlässig, gibt es aber nur mit
GCC und Clang unter Linux und macOS, nicht mit MinGW und MSVC.

**Zwei Sperren in verschiedener Reihenfolge.** Thread 1 sperrt A, dann B;
Thread 2 sperrt B, dann A: Deadlock. Entweder immer dieselbe Reihenfolge
oder `std::scoped_lock` (C++17) bzw. `std::lock` (C++11).

## Merksatz

> Nicht teilen ist besser als sperren. Wenn teilen, dann mit der Sperre im
> selben Objekt und `lock_guard` statt `unlock`. Wer einen Thread startet,
> besitzt ihn. Ein data race ist undefined behavior, und `volatile` ändert
> daran nichts.

\newpage

# C++17 im Einzelnen

## Worum es geht

C++17 bringt kein neues Denken. Was der Kurs bis hierher über ownership,
Wertsemantik, Typen und Fehlerbehandlung gesagt hat, gilt unverändert. C++17
macht einige Dinge kürzer und holt einige Konventionen in die Sprache, die
vorher nur im Kommentar standen. Ein Teil davon kam in den früheren
Kapiteln schon vor: `std::optional` bei der Fehlerbehandlung,
`std::string_view` und `std::from_chars` bei „Absicht ausdrücken“,
`std::scoped_lock` bei der Nebenläufigkeit, die garantierte copy elision bei
Wertsemantik und Move. Dieses Kapitel sammelt den Rest.

## Wie es funktioniert

**`std::optional<T>`** (C++17, `<optional>`) enthält entweder ein `T` oder
nichts. Der Wert liegt im `optional` selbst, nicht auf dem Heap: Ein
`std::optional<int>` ist ein `int` plus ein Flag, aufgerundet auf die
Ausrichtung.

```cpp
auto read_calibration(int channel) -> std::optional<Calibration> {
    if (!eeprom_valid(channel)) return std::nullopt;
    return Calibration{10 * channel, 100 + channel};
}

if (const auto cal = read_calibration(2))     // true, wenn ein Wert da ist
    apply(cal->offset, cal->gain);
```

Es ersetzt drei klassische Muster: `bool` mit Ausgabeparameter,
Sonderwerte wie `-1` oder `0xFF`, und Zeiger, die nur für „vielleicht“
stehen.

**Structured bindings** (C++17) geben den Teilen eines Objekts Namen. Das
geht mit `std::pair`, `std::tuple`, `std::array`, C-Arrays und Strukturen
mit öffentlichen Membern:

```cpp
const auto [lo, hi] = std::minmax_element(block.begin(), block.end());
for (const auto& [address, name] : registers) { /* ... */ }
```

**`if` und `switch` mit Initialisierung** (C++17) haben vor der Bedingung
eine Anweisung, deren Variablen nur im `if` und seinem `else` leben:

```cpp
if (const auto it = std::find_if(regs.begin(), regs.end(), is_data);
    it != regs.end())
    use(*it);
```

**`if constexpr`** (C++17) wertet die Bedingung beim Übersetzen aus. In
einem Template werden die nicht gewählten Zweige für den jeweiligen Typ
nicht instanziiert. Damit wird aus mehreren Überladungen mit Tag-Argumenten
(`std::true_type`, `std::false_type`) eine Funktion:

```cpp
template <typename T>
auto put_be(std::uint8_t* out, T value) -> std::size_t {
    if constexpr (std::is_enum_v<T>) {
        using U = std::make_unsigned_t<std::underlying_type_t<T>>;
        return put_unsigned(out, static_cast<U>(value));
    } else if constexpr (std::is_integral_v<T>) {
        return put_unsigned(out, static_cast<std::make_unsigned_t<T>>(value));
    } else {
        static_assert(sizeof(T) == 0, "Typ wird nicht unterstuetzt");
    }
}
```

**Ableitung von Template-Argumenten bei Klassen** (class template argument
deduction, CTAD, C++17): Wie bei Funktionstemplates leitet der Compiler die
Template-Argumente aus dem Konstruktoraufruf ab. `std::lock_guard
lock{m};` statt `std::lock_guard<std::mutex> lock{m};`, `std::pair p{1,
2.5};` statt `std::make_pair(1, 2.5)`.

**Attribute** (C++17) sagen dem Compiler, was vorher im Kommentar stand:
`[[nodiscard]]` an einer Funktion oder einem Typ lässt ihn warnen, wenn der
Rückgabewert verworfen wird. `[[fallthrough]];` markiert ein beabsichtigtes
Durchfallen im `switch`. `[[maybe_unused]]` unterdrückt die Warnung für eine
Variable, die nur in `assert` benutzt wird.

**`inline`-Variablen** (C++17): Eine Variable im Header, die `inline`
deklariert ist, gibt es einmal im Programm, egal in wie vielen
Übersetzungseinheiten der Header steht. `inline constexpr` ersetzt
`static const` im Header (eine Kopie je Übersetzungseinheit) und die
Kombination aus `extern` im Header und Definition in einer `.cpp`.
`static constexpr`-Member einer Klasse sind ab C++17 automatisch `inline`.

**Verschachtelte Namespaces** (C++17): `namespace drv::uart { }` statt
`namespace drv { namespace uart { } }`.

## Was man wissen muss

**Zugriff auf `optional`.** `if (opt)` oder `opt.has_value()` prüft. `*opt`
und `opt->` greifen ohne Prüfung zu; ist kein Wert da, ist das undefined
behavior. `opt.value()` prüft und wirft `std::bad_optional_access`. Ohne
Exceptions bleiben `*opt` nach einer Prüfung und `opt.value_or(ersatz)`.

**`optional` sagt nicht, warum.** Es kennt nur „Wert“ und „kein Wert“. Für
„kein Wert, weil …“ gibt es in C++23 `std::expected<T, E>`. In C++17 nimmt
man ein eigenes Ergebnis-Template oder `std::variant<T, Error>`.

**Structured bindings binden nach Position.** `auto [lo, hi]` und `auto
[hi, lo]` übersetzen beide. Bei Strukturen ist die Reihenfolge die der
Member-Deklaration.

**`if constexpr` gibt es nur in Templates sinnvoll.** Außerhalb eines
Templates werden beide Zweige übersetzt und müssen gültig sein. Die
Unterdrückung gilt nur für Code, der vom Template-Parameter abhängt.

**Welcher Compiler was kann.** Nach Kenntnisstand, nicht geprüft: GCC hat
den Sprachkern von C++17 ab Version 7 vollständig, MSVC ab 19.14 (Visual
Studio 2017 15.7). `std::from_chars` für Gleitkommazahlen kam erst mit GCC
11 und MSVC 19.24. GCC übersetzt ab Version 11 ohne Schalter als C++17,
vorher ist `-std=c++17` nötig. MSVC braucht immer `/std:c++17`. Mit CMake
erledigt `target_compile_features(ziel PRIVATE cxx_std_17)` beides.

## Fallstricke

**CTAD leitet aus den Argumenten ab, nicht aus der Absicht.** `std::array
frame{0x02, 0x41, 0x03}` ist `std::array<int, 3>`, nicht ein Array von
Bytes. `std::vector v{5, 1}` hat zwei Elemente. Wo der Typ zählt, schreibt
man ihn hin.

**Structured bindings kopieren mit `auto`.** `auto [a, b] = s;` kopiert `s`.
Wer nur lesen will, schreibt `const auto&`. Ein Lambda kann die Namen in
C++17 nicht erfassen; das kam mit C++20.

**`std::optional<T&>` gibt es nicht.** Für „vielleicht eine Referenz“
bleibt der Zeiger.

**`static_assert(false)` im letzten Zweig.** Ein `static_assert`, der nicht
vom Template-Parameter abhängt, schlägt immer an, auch wenn der Zweig nie
gewählt wird. Man schreibt deshalb `static_assert(sizeof(T) == 0, ...)`.
Formal war auch das bis C++20 „ill-formed, no diagnostic required“; alle
gängigen Compiler akzeptieren es, und C++23 hat es ausdrücklich erlaubt.

**`[[nodiscard]]` ist eine Warnung.** Wer Warnungen ignoriert, ignoriert
sie auch hier.

## Merksatz

> C++17 ist dasselbe Denken mit weniger Schreibarbeit. `optional` statt
> Sonderwert, Namen statt `.first`, eine Funktion statt Tag-Überladungen,
> Attribute statt Kommentare. Was ihr davon nutzen könnt, entscheidet der
> älteste Compiler im Projekt.

\newpage

# Häufige Einwände

Die Einwände in diesem Kapitel sind echte Einwände. Sie stammen von
Entwicklern, die ihr Handwerk beherrschen, und die meisten haben einen
wahren Kern — manche sogar einen sehr großen. Ein Kapitel, das sie
wegwischt, wäre wertlos.

Jeder Abschnitt ist deshalb dreigeteilt: *was daran stimmt*, *was nicht
stimmt*, und *woran man es nachprüfen kann*. Der letzte Teil ist der
wichtigste. In dieser Diskussion gewinnt nicht die bessere Meinung, sondern
die Messung.

Das Kapitel wächst mit dem Heft. Aufgenommen sind nur Einwände, die sich mit
den bisher behandelten Konzepten beantworten lassen; weitere kommen dazu,
sobald die zugehörigen Abschnitte stehen.

## „Das kostet Performance."

**Was daran stimmt:** Für `shared_ptr` ist das richtig (siehe Abschnitt 5).
Ebenso für `std::function`, für `std::map`, für Exceptions auf dem
Fehlerpfad und für jeden Container, der dynamisch allokiert, wo vorher ein
festes Feld stand. Wer behauptet, modernes C++ sei immer gratis, hat
unrecht.

Richtig ist auch, dass Debug-Builds mit Standardbibliothek deutlich
langsamer sind als handgeschriebener C-Code — bei MSVC durch
Iterator-Debugging teils um eine Größenordnung.

**Was nicht stimmt:** Die Konstrukte, um die es in diesem Kurs vor allem
geht, kosten nichts:

- `unique_ptr` mit zustandslosem Deleter ist so groß wie ein Rohzeiger und
  erzeugt mit Optimierung denselben Maschinencode wie ein korrektes
  `new`/`delete`-Paar
- eine RAII-Klasse um ein Handle erzeugt dieselben Instruktionen wie
  `open` und `close` von Hand
- Lambdas und Funktionsobjekte sind *schneller* als Funktionszeiger, weil
  der Aufruf inline eingesetzt werden kann, statt über eine Indirektion zu
  laufen

Das ist keine Behauptung, sondern Entwurfsziel der Sprache: *You don't pay
for what you don't use.*

**Woran man es nachprüft:** Compiler Explorer, beide Fassungen nebeneinander,
`-O2`. Der erzeugte Code ist bei RAII und `unique_ptr` identisch; oft ist er
beim modernen Code kürzer, weil die Fehlerpfade zusammenfallen. Wer die
Vermutung hat, ein Konstrukt koste etwas, kann das in zwei Minuten selbst
prüfen — und sollte es tun, statt es zu glauben oder zu bestreiten.

**Die Rückfrage, die lohnt:** *An welcher Stelle genau?* Performance-Sorgen
sind fast immer pauschal. Konkret geworden lösen sie sich meist auf, und wo
nicht, hat man einen echten Fund gemacht.

## „Der Code wird unlesbar."

**Was daran stimmt:** Templates können Fehlermeldungen erzeugen, die
dreihundert Zeilen lang sind. Tief verschachtelte `auto`-Ketten,
SFINAE-Konstruktionen und Metaprogrammierung sind schwer zu lesen. Wer in
den Nullerjahren mit Template-Bibliotheken zu tun hatte, hat berechtigte
Narben.

**Was nicht stimmt:** Dass dieser Kurs dorthin führt. Die Idiome hier sind
das Gegenteil von Metaprogrammierung — sie sind kürzer als der Code, den sie
ersetzen:

```cpp
// vorher
FILE* f = fopen(path, "r");
if (!f) { ... }
char* buf = (char*)malloc(n);
if (!buf) { fclose(f); ... }
...
free(buf);
fclose(f);

// nachher
auto f = FilePtr{fopen(path, "r")};
if (!f) { ... }
std::vector<char> buf(n);
...
```

**Woran man es nachprüft:** Zeilen zählen, an einer echten Funktion aus dem
eigenen Projekt. Und die zweite Zahl, die mehr zählt: *Wie viele
Fehlerpfade gibt es, und an wie vielen Stellen steht Aufräumcode?* Vorher
oft an fünf Stellen, nachher an keiner.

## „Ich weiß doch, wann ich aufräumen muss."

**Was daran stimmt:** Vermutlich ja. Wer zwanzig Jahre C schreibt, hat
`free` an der richtigen Stelle im Blut, und der Code funktioniert.

**Was nicht stimmt:** Dass es darum geht. Es geht um drei andere Dinge:

- **Die Änderung in sechs Monaten.** Jemand fügt einen neuen Fehlerausgang
  ein und übersieht eine der fünf Freigaben. Mit RAII ist jeder neue
  Fehlerausgang automatisch korrekt — das ist der eigentliche Gewinn, und er
  liegt in der Zukunft, nicht im Jetzt.
- **Der Aufrufer.** Eine Funktion, die ein Handle herausgibt, verlagert die
  Pflicht in fremden Code. Dort weiß es niemand im Blut.
- **Die Fehlerpfade, die niemand testet.** Der Pfad, auf dem `malloc`
  scheitert, wird selten durchlaufen und fast nie getestet. Genau dort
  stecken die Lecks.

**Woran man es nachprüft:** Eine beliebige Funktion mittlerer Größe aus dem
eigenen Projekt nehmen und zählen, an wie vielen Stellen dieselbe Ressource
freigegeben wird. Dann prüfen, ob an allen Stellen wirklich dasselbe steht.
Die Trefferquote ist erfahrungsgemäß ernüchternd — und zwar auch bei
sorgfältig gepflegtem Code.

## „Bei uns sind Exceptions verboten."

**Was daran stimmt:** Eine verbreitete und oft begründete Vorgabe — wegen
Codegröße, wegen Determinismus, wegen Zertifizierung, oder weil eine ältere
Toolchain sie schlecht unterstützt.

**Was nicht stimmt:** Dass damit der Rest hinfällig wäre. RAII ist von
Exceptions unabhängig. Der Destruktor läuft bei jedem Verlassen des
Gültigkeitsbereichs — auch bei `return -1`. Ohne Exceptions sieht die
Funktion so aus:

```cpp
auto process(const char* path) -> int {
    auto f = FilePtr{fopen(path, "rb")};
    if (!f) return -1;            // aufgeraeumt
    std::vector<char> buf(BUFSZ);
    if (read(f, buf) != BUFSZ) return -2;   // aufgeraeumt
    return 0;
}
```

Kein `goto cleanup`, keine Kaskade, keine duplizierten Freigaben — und keine
einzige Exception. Ownership, RAII, Smart Pointer, Funktionsobjekte und
Lambdas gelten unverändert, und ebenso alles, was in den weiteren Bausteinen
noch folgt.

Exceptions sind in diesem Kurs genau ein Thema von neun, und es wird
gleichrangig mit fehlercodebasierten Varianten behandelt. Ausführlich im
Kapitel „Fehlerbehandlung“, dort auch mit gemessener Codegröße.

## „Wir haben Millionen Zeilen Altcode. Das lohnt sich nicht mehr."

**Was daran stimmt:** Eine Umstellung des Bestands ist nicht finanzierbar,
und sie wäre auch fachlich falsch. Funktionierender, abgehangener Code wird
durch Umschreiben erst einmal schlechter.

**Was nicht stimmt:** Dass deshalb nichts zu gewinnen wäre. Der Gewinn
entsteht an drei Stellen, und keine davon erfordert einen großen Umbau:

- **Neuer Code.** Jede neue Funktion, jede neue Klasse. Das ist die Mehrheit
  des Aufwands über die nächsten Jahre.
- **Die Grenze zum Alten.** Ein `unique_ptr` mit eigenem Deleter um eine
  bestehende C-API ist eine einzige `using`-Zeile und ändert am alten Code
  nichts. Der Bestand bleibt, wie er ist; neuer Code gegen ihn wird sicher.
- **Stellen, die man ohnehin anfasst.** Wenn ein Bug in einer Funktion
  behoben wird, kostet es wenig, dabei die Cleanup-Kaskade zu entfernen.

**Die Rückfrage, die lohnt:** *Wie viel von dem Code, den ihr in den
nächsten drei Jahren schreibt, existiert heute schon?* Der Anteil ist
kleiner, als es sich anfühlt.

## „Debuggen wird schwerer."

**Was daran stimmt:** In den Debugger tritt man beim Schrittlaufen durch
Bibliotheksvorlagen, und ein `std::vector` ohne eingerichtete Anzeige ist
eine Zeigerwüste. Debug-Builds sind langsamer.

**Was nicht stimmt:** Dass das ein Zustand ist, den man hinnehmen muss.
Beides ist konfigurierbar: GDB bringt Pretty Printer für die
Standardbibliothek mit, CLion und Visual Studio zeigen Container und Smart
Pointer standardmäßig lesbar an, und Schritte in Bibliothekscode lassen sich
überspringen.

**Was dagegen steht:** Die Fehler, die man mit RAII gar nicht erst bekommt,
sind genau die, deren Debugging Tage kostet — Lecks, doppelte Freigabe,
Zugriff nach Freigabe. Ein Nachmittag Debugger-Konfiguration gegen eine
Fehlerklasse, die verschwindet, ist ein gutes Geschäft.

## „`shared_ptr` überall löst das Problem doch auch."

**Was daran stimmt:** Es funktioniert, und es ist besser als Rohzeiger ohne
Ownership-Konzept.

**Was nicht stimmt:** Dass es dasselbe wäre. `shared_ptr` sagt „irgendwer
räumt irgendwann auf" und beantwortet die Entwurfsfrage damit gerade nicht.
Dazu kommen Kosten (atomarer Zähler, Kontrollblock, doppelte Zeigergröße),
eine Lebensdauer, die man im Code nicht mehr ablesen kann, und die
Möglichkeit von Zyklen, die lecken.

Details in Abschnitt 5. Die nützliche Frage im Einzelfall ist immer
dieselbe: *Wer außer dieser einen Stelle besitzt das Objekt noch?* Lautet die
Antwort „niemand", ist `unique_ptr` richtig.

## „Das ist doch alles Geschmackssache."

**Was daran stimmt:** Für manche Fragen ja — Namenskonventionen, wie viel
`auto`, wie lang eine Funktion sein darf.

**Was nicht stimmt:** Dass es hier zuträfe. Die Aussagen in diesem Kurs sind
überwiegend überprüfbar:

- Ob zwei Fassungen denselben Maschinencode erzeugen: nachlesbar
- Ob ein Fehlerpfad eine Ressource freigibt: nachzählbar
- Ob ein Programm leckt: messbar
- Ob ein Konstrukt laut Standard definiert ist: nachlesbar

Wo etwas Geschmackssache ist, wird das im Kurs gesagt. Der Rest ist es
nicht.

## „Dafür habe ich keine Zeit, ich muss liefern."

**Was daran stimmt:** Der häufigste und ehrlichste Einwand. Unter Termindruck
schreibt man, was man kann, nicht was besser wäre.

**Was nicht stimmt:** Dass der moderne Weg langsamer wäre. Er ist kürzer zu
schreiben — weniger Zeilen, keine Cleanup-Pfade, kein Nachdenken darüber, wer
wo freigibt. Die Umstellung kostet einmalig Aufmerksamkeit; danach ist sie
die schnellere Variante.

Teuer ist nicht das Lernen, sondern das Pendeln zwischen zwei Denkweisen.
Deshalb ist es sinnvoller, es in einem Zug zu tun, als es über Monate zu
verdünnen.

## „`std::move` ist doch nur eine Optimierung."

**Was daran stimmt:** Für Daten ist es eine. Ein `std::vector` oder
`std::string` wird in konstanter Zeit verschoben statt elementweise
kopiert. Wer nur mit kleinen `struct`s arbeitet, merkt davon wenig, weil
Move dort eine Kopie ist.

**Was nicht stimmt:** Dass es nur das ist. Für Ressourcen ist Move die
Operation, die einen nicht kopierbaren Typ überhaupt brauchbar macht. Ohne
Move kann ein Handle nicht zurückgegeben, nicht in einem Container gehalten
und nicht an eine Funktion übergeben werden, die es behält. Dann wandert es
als Zeiger, und der Besitz steht im Kommentar. Mit Move steht er in der
Signatur: Ein Parameter per Wert vom Typ eines Handles heißt „ich übernehme
das“.

**Woran man es nachprüft:** Ein C++98-Handle mit privatem Kopierkonstruktor
nehmen und versuchen, es aus einer Funktion zurückzugeben, die vorher
prüft, ob das Gerät antwortet. Es geht nicht ohne `new`. Mit zwei
Move-Operationen geht es, und das `delete` auf dem Fehlerpfad, das man
vergessen kann, gibt es nicht mehr.

## „Getter und Setter für alles, das ist Objektorientierung."

**Was daran stimmt:** Private Member und Zugriffsfunktionen erlauben, die
Darstellung später zu ändern, ohne die Aufrufer anzufassen. Das ist ein
echter Vorteil, allerdings nur im Quelltext: Neu übersetzt werden muss
trotzdem, weil die privaten Member im Header stehen (Abschnitt Typen und
Invarianten, Fallstricke).

Richtig ist auch, dass ein Setter nichts kostet. Im Klassenrumpf definiert
ist er implizit `inline` und wird mit Optimierung eingesetzt. Wer Setter
mit Performance ablehnt, argumentiert falsch und wird zu Recht widerlegt.
Ein echter Aufruf bleibt nur im Debug-Build, bei Definition in der `.cpp`
ohne LTO, über DLL-Grenzen und bei `virtual`.

**Was nicht stimmt:** Dass sie dadurch etwas schützen. Ein Setter, der
jeden Wert annimmt, ist ein öffentliches Feld mit mehr Schreibarbeit. Der
Zweck der Kapselung ist, dass ein Objekt nur gültige Zustände annimmt. Ein
Typ ohne Invariante darf ein `struct` mit öffentlichen Feldern sein, ein Typ
mit Invariante braucht Änderungsfunktionen, die sie prüfen, und keine
Setter. Hängt die Regel an mehreren Feldern, kann sie ein Setter pro Feld
gar nicht prüfen; dann braucht es eine Operation, die das Ganze ändert
(`setTiming(period, pulse)` statt `setPeriod` und `setPulse`).

**Woran man es nachprüft:** Für jeden Setter fragen: Welche Regel prüft er?
Fällt die Antwort „keine“ aus, schützt die Kapselung nichts, und das Feld
kann genauso gut öffentlich sein.

## „Makros kann ich lesen, Templates nicht."

**Was daran stimmt:** Template-lastige Bibliotheken können unlesbar sein,
und ihre Fehlermeldungen füllen Seiten.

**Was nicht stimmt:** Dass Makros leichter zu verstehen wären. Ein Makro ist
leicht zu lesen, aber was es bewirkt, sieht man erst nach der Ersetzung,
die man im Kopf machen muss: `2 * FRAME_SIZE` mit `#define FRAME_SIZE 4 + 60`
ist 68. Ein Template wie `RingBuffer<T, N>` braucht zum Lesen genau ein
neues Konzept: „ein Bauplan mit zwei Parametern“. Selbst Template-Bibliotheken
zu schreiben ist nicht nötig, um Templates zu benutzen.

**Woran man es nachprüft:** Im eigenen Projekt ein funktionsartiges Makro
suchen und prüfen, ob jedes Argument geklammert ist und genau einmal
ausgewertet wird.

## „`auto` versteckt den Typ."

**Was daran stimmt:** Wenn der Leser den Typ zum Verstehen braucht und er
nirgends steht, ist `auto` ein Hindernis. Im Review gibt es keine IDE, die
ihn anzeigt.

**Was nicht stimmt:** Dass ein hingeschriebener Typ sicherer wäre. Ein
hingeschriebener Typ, der nicht zum Ausdruck passt, wandelt still um:
`std::uint16_t total = a + b;` schneidet ab, `auto total = a + b;` nicht.
`auto` übernimmt den Typ, den der Ausdruck tatsächlich hat.

**Woran man es nachprüft:** Mit `-Wconversion` bauen und zählen, wie viele
Warnungen an Stellen kommen, wo ein Typ hingeschrieben wurde. Faustregel:
`auto`, wenn der Typ im selben Ausdruck steht oder der exakte Typ der Punkt
ist; den Typ hinschreiben, wenn der Leser ihn braucht.

## „Eigene Schleifen sind klarer als Algorithmen."

**Was daran stimmt:** Für den Autor ist die eigene Schleife klar, und es
gibt Fälle, in denen ein Algorithmus sich verbiegen muss: Rückwärtssuche,
zwei Bereiche mit unterschiedlicher Schrittweite, Schleifen mit mehreren
Abbrüchen. Dort ist eine Schleife vertretbar.

**Was nicht stimmt:** Dass das der Normalfall wäre. Die meisten Schleifen
zählen, suchen, prüfen, entfernen oder summieren. Für den Leser ist jede
davon eine kleine Aufgabe: Startwert, Grenze, Schrittweite und Abbruch
prüfen und daraus ableiten, was gemeint war. `count_if(…, is_error)` ist
die Antwort ohne die Aufgabe, und Startwert, Grenze und Abbruch kann man
nicht falsch schreiben, weil man sie nicht schreibt.

**Woran man es nachprüft:** Im eigenen Code zehn Schleifen nehmen und für
jede den Algorithmus aufschreiben, der sie beschreibt. Zählen, wie viele
übrig bleiben. Für die anderen im Compiler Explorer vergleichen, was der
Compiler aus beiden Fassungen macht.

## „Die Standardbibliothek allokiert — das geht bei uns nicht."

**Was daran stimmt:** Container wie `std::vector`, `std::string`,
`std::map` allokieren, ebenso `std::function`, `std::shared_ptr` und die
Streams. In Umgebungen ohne Heap sind sie ausgeschlossen.

**Was nicht stimmt:** Dass das die Standardbibliothek wäre. `std::array`,
`std::string_view`, `std::optional`, fast alle Algorithmen, Lambdas und
`std::unique_ptr` mit eigenem Deleter allokieren nicht. Ausnahmen unter
den Algorithmen sind `stable_sort`, `stable_partition` und `inplace_merge`
sowie die parallelen Fassungen. Was übrig bleibt, ist der größere Teil
dessen, was dieser Kurs zeigt.

**Woran man es nachprüft:** Ein Beispiel mit einem überschriebenen
globalen `operator new`, der eine Meldung ausgibt oder abbricht, bauen und
laufen lassen. Oder beim Linken prüfen, ob `operator new` und `malloc`
überhaupt referenziert werden.

## „Ich weiß doch, was der Compiler daraus macht."

**Was daran stimmt:** Erfahrene Entwickler kennen ihren Compiler, und der
Blick in den erzeugten Code ist eine gute Gewohnheit. Für Code ohne
undefined behavior ist das Wissen belastbar.

**Was nicht stimmt:** Dass es für Code mit undefined behavior trägt. Dort
hängt das Ergebnis an Version, Optimierungsstufe und Nachbarcode. Eine
Überlaufprüfung nach der Addition ist im Debug-Build da und im
Release-Build weg, mit demselben Compiler. Seit etwa 15 Jahren nutzen GCC
und Clang solche Annahmen systematisch, und jede Version nutzt sie etwas
mehr.

**Woran man es nachprüft:** Beispiel `08/a-signed-overflow` mit `-O0` und
`-O2` bauen und die Ausgaben vergleichen, dann beide Fassungen im Compiler
Explorer nebeneinanderlegen. Danach im eigenen Code nach Prüfungen der Form
`if (a + b < a)` suchen.

## „`volatile` reicht für Nebenläufigkeit."

**Was daran stimmt:** `volatile` verhindert, dass der Compiler einen
Zugriff weglässt oder aus einer Schleife herauszieht. Ein Flag, das ein
anderer Thread setzt, wird damit tatsächlich jedes Mal gelesen. Auf einem
Kern, bei Zugriffen, die der Prozessor ohnehin unteilbar ausführt, hat das
in der Praxis oft funktioniert. Und für Hardware-Register ist `volatile`
genau richtig.

**Was nicht stimmt:** Dass es Synchronisation ist. `volatile` macht
`++` nicht unteilbar: Lesen, Addieren und Schreiben bleiben drei Schritte,
und ein anderer Thread kann dazwischen kommen. Es ordnet auch keine anderen
Zugriffe: Daten, die vor dem Setzen eines `volatile`-Flags geschrieben
wurden, muss ein anderer Kern nicht sehen, wenn er das Flag sieht. Nach dem
Standard ist jeder solche Zugriff ein data race und damit undefined
behavior.

**Woran man es nachprüft:** Beispiel `09/b-data-race`: zwei Threads, je
eine Million `++` auf einem `volatile`-Zähler, Ergebnis bei jedem Lauf
anders und weit unter zwei Millionen. Dann `09/e-visibility` mit `-O0`,
`-O1` und `-O2`: Ohne Synchronisation läuft die Warteschleife durch, hängt
oder ist ganz verschwunden. Mit `std::atomic` stimmt beides in jeder Stufe.

## „Kopieren ist teuer, deshalb überall Zeiger."

**Was daran stimmt:** Eine Kopie kann teuer sein. Ein `std::vector` mit
einer Million Messwerten, ein `std::string` mit einem Telegramm, ein
Objekt, das beim Kopieren allokiert: Wer so etwas versehentlich per Wert
durch zehn Funktionen reicht, merkt es. Und vor C++11 gab es kein Move,
vor C++17 keine garantierte copy elision. Die Gewohnheit, große Objekte
per Zeiger zu übergeben, war damals vernünftig.

**Was nicht stimmt:** Dass daraus „überall Zeiger“ folgt. Drei Fälle muss
man unterscheiden:

- *Lesen:* Ein Parameter, der nur gelesen wird, ist `const T&`. Das ist so
  billig wie ein Zeiger, kann aber nicht null sein und sagt, dass nichts
  verändert wird.
- *Ergebnis:* Bei der Rückgabe per Wert wird meist gar nicht kopiert. Für
  `return T{...};` garantiert C++17, dass das Objekt direkt beim Aufrufer
  entsteht; für `return t;` tun das GCC und MSVC mit Optimierung in der
  Regel (NRVO), und wo nicht, wird seit C++11 verschoben statt kopiert. Ein
  Out-Parameter ist dagegen nicht gratis: Der Aufrufer muss das Objekt
  vorher anlegen, und weil der Compiler nicht weiß, ob der Zeiger auf eine
  Eingabe zeigt, muss er jeden Schreibzugriff sofort ausführen.
- *Kleine Objekte:* Für `int`, Handles, starke Typen und kleine
  Strukturen ist die Kopie billiger als der Zeiger, denn sie liegt im
  Register und muss nicht über den Speicher gelesen werden.

Der eigentliche Preis des Zeigers steht nicht im Maschinencode: Wer einen
Zeiger hält, muss wissen, wem die Daten gehören, wie lange sie leben und
wer sie sonst noch verändert. Genau diese Fragen beantwortet ein Wert von
selbst.

**Woran man es nachprüft:** Beispiel `02/c-copy-count`: Ein Typ mit 256
Bytes Nutzlast zählt jede Kopie. Normal gebaut wird nur bei der Übergabe
per Wert kopiert. Mit `-fno-elide-constructors` (nur GCC) sieht man, welche
Kopien der Compiler sonst einspart. Dann `02/a-out-param` im Compiler
Explorer mit `-O2`: Out-Parameter und Rückgabe per Wert nebeneinander. Die
Rückfrage, die lohnt, ist dieselbe wie beim Performance-Einwand: *Welche
Kopie genau, und wie oft?*

## Ein Wort zum Widerstand

Wer seit zwanzig Jahren C schreibt, hat ein Modell im Kopf, das
funktioniert. Es bei jemandem auszutauschen heißt, ihn für eine Weile
langsamer und unsicherer zu machen — und das ist unangenehm, besonders für
Leute, die sonst die Souveränen im Raum sind.

Dieses Unbehagen ist normal und geht vorüber. Was dabei hilft:

- Nicht alles auf einmal. Ownership und RAII zuerst; der Rest folgt fast von
  selbst.
- An echtem Code arbeiten, nicht an Spielzeugbeispielen.
- Jede Behauptung nachprüfen, statt sie zu glauben. Wer skeptisch ist, hat
  mit Compiler Explorer und Sanitizern bessere Werkzeuge als jede
  Kursunterlage.

Und die eine Sache, die man nicht mitlernen muss: Die alte Arbeit war nicht
falsch. Sie war das Beste, was die Sprache damals hergab.
