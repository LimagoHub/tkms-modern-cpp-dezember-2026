# 04-types-invariants

## Worum es geht

Eine Invariante ist eine Aussage über ein Objekt, die immer gilt, solange es
lebt: Der Port ist konfiguriert. Die Stützstellen sind aufsteigend
sortiert. Der Puls ist nicht länger als die Periode. Im klassischen C++
stehen solche Aussagen im Kommentar, und ob sie gelten, hängt davon ab, dass
jeder Aufrufer die Regeln kennt: erst `init()`, dann benutzen; dieses Feld
nicht direkt ändern; den `int` in Millisekunden übergeben.

Modernes C++ hat dafür kein neues Sprachmittel, sondern benutzt die
vorhandenen konsequent: Der Konstruktor stellt die Invariante her, private
Member und `const` schützen sie, und Typen sorgen dafür, dass ungültige
Werte gar nicht erst entstehen. Das ist die Brücke zur Objektorientierung,
und zwar ganz ohne Vererbung.

## Die Denkumstellung

Die alte Frage lautet: *Was muss der Aufrufer beachten?* Die Antwort steht
im Kommentar oder im Handbuch.

Die neue Frage lautet: *Was kann der Aufrufer falsch machen?* Jede Antwort
darauf ist ein Kandidat für einen Typ, der es verhindert.

Drei Werkzeuge gehören dazu:

- **Der Konstruktor stellt die Invariante her.** Ein Objekt, das existiert,
  ist benutzbar. `init()` und das Flag `initialized` verschwinden.
- **Typen statt `int`.** `enum class` (C++11) für Auswahlwerte,
  `std::chrono` (C++11) für Zeiten, kleine eigene Typen für Kanäle,
  Verstärkungen und Adressen. Der Compiler lehnt Vertauschungen ab.
- **`const` und private Member schützen die Invariante.** Wer nur liest,
  bekommt `const`. Wer ändert, geht durch eine Funktion, die die Invariante
  prüft.

## Beispiele

Jedes Beispiel ist ein eigenständiges Teilprojekt.

### a-init-method: Zweiphasige Initialisierung

Pfad: [`a-init-method/before`](a-init-method/before/main.cpp), [`a-init-method/after`](a-init-method/after/main.cpp)

Ein UART-Port wird angelegt und dann mit `init(baud, data_bits)`
konfiguriert. In `before` vertauscht ein Aufrufer die Argumente und
ignoriert den Rückgabewert, ein anderer vergisst `init()` ganz. Beides
merkt erst `send` zur Laufzeit:

```text
  [start] gesendet mit 115200 Baud, 8 Datenbits
  [AT] verworfen, Port nicht initialisiert
  [ping] verworfen, Port nicht initialisiert
```

In `after` nimmt der Konstruktor `Baud` und `DataBits` als `enum class`.
Jeder Wert dieser Typen ist gültig, also kann der Konstruktor nicht
scheitern. Vertauschen, `int` übergeben oder den Port ohne Konfiguration
anlegen sind Compilefehler (im Code als Kommentar).

Frage im Seminar: Wie viele Zustände hat ein `Uart` in `before`, und in
wie vielen davon darf man `send` aufrufen?

### b-strong-types: Einheiten und Bedeutungen im Typ

Pfad: [`b-strong-types/before`](b-strong-types/before/main.cpp), [`b-strong-types/after`](b-strong-types/after/main.cpp)

`set_timeout(int)` erwartet Millisekunden und bekommt Sekunden.
`configure(int channel, int gain)` bekommt die Argumente vertauscht.

```text
  Timeout: 2 ms
  Kanal 8 mit Verstaerkung 1
```

In `after` nimmt `set_timeout` ein `std::chrono::milliseconds`. Der
Aufrufer übergibt `2s` (Literal, C++14), die Umrechnung macht `chrono`.
`Channel` und `Gain` sind zwei Strukturen mit je einem `int` und einem
`explicit`-Konstruktor. Ausgabe: `Timeout: 2000 ms`, `Kanal 1 mit
Verstaerkung 8`.

Frage im Seminar: `seconds` wird still in `milliseconds` umgewandelt. Was
passiert umgekehrt, bei `void f(std::chrono::seconds); f(1500ms);`?

### c-const-invariant: Getter, die das Innere herausgeben

Pfad: [`c-const-invariant/before`](c-const-invariant/before/main.cpp), [`c-const-invariant/after`](c-const-invariant/after/main.cpp)

Eine Kalibriertabelle sucht mit binärer Suche und setzt deshalb voraus,
dass die Stützstellen aufsteigend sortiert sind. In `before` gibt
`points()` einen `int*` heraus, und ein Aufrufer justiert „kurz nach“.
Danach liefert die Suche ein falsches Segment:

```text
  Segment fuer 250: 2
  Stuetzstellen: 100 350 300 400
  Segment fuer 250: 1
```

Nebenbei: `print` kann keine `const Calibration&` nehmen, weil `size()`
nicht `const` ist. In `after` sind alle lesenden Funktionen `const`,
`points()` liefert `const int*`, und Ändern geht nur über `adjust`, das die
Reihenfolge prüft und `350` an Stelle 1 ablehnt.

Frage im Seminar: Ist `adjust` ein Setter? Was unterscheidet es von
`void set_point(int i, int v) { raw_[i] = v; }`?

### d-virtual-in-constructor: „Wir brauchen init(), weil der Konstruktor virtuell aufrufen muss“

Pfad: [`d-virtual-in-constructor/before`](d-virtual-in-constructor/before/main.cpp),
[`d-virtual-in-constructor/after-argument`](d-virtual-in-constructor/after-argument/main.cpp),
[`d-virtual-in-constructor/after-factory`](d-virtual-in-constructor/after-factory/main.cpp)

Dieses Beispiel benutzt Vererbung, obwohl das Seminar sie sonst meidet. Es
beantwortet einen Einwand aus dem Seminar, und der kommt aus Code mit
Gerätehierarchien.

Der Einwand ist berechtigt: Im Konstruktor der Basisklasse ist ein
virtueller Aufruf nicht polymorph. Während `Device::Device()` läuft, ist
das Objekt ein `Device`. Der `Uart`-Teil existiert noch nicht, seine Member
sind noch nicht initialisiert. Der Aufruf landet in `Device::region()`; wäre
die Funktion pure virtual, wäre es undefined behavior (in der Praxis meist
ein Abbruch mit „pure virtual function call“). Das gilt in C++98 genauso wie
heute. Daraus folgt aber nicht `init()`, sondern eine von zwei Lösungen.

In `before` fragt der Konstruktor von `Device` das Registerfenster virtuell
ab und bekommt 0. Deshalb gibt es `init()`, das Fenster und Selbsttest
nachholt, mit den bekannten Folgen aus `a-init-method`:

```text
  im Konstruktor von Device: region() = 0x00000000
  [0x40011000] 'start' gesendet
  [0x40004400] 'AT' verworfen, nicht initialisiert
  [0x00000000] 'ping' verworfen, nicht initialisiert
```

(Ausgabe gekürzt, die Konstruktorzeile erscheint für jedes Gerät.)

**Variante 1, `after-argument`: Nach oben reichen statt nach unten fragen.**
Meist wollte die Basis nicht Verhalten, sondern Daten: eine Adresse, eine
Puffergröße, einen Namen. Die berechnet die abgeleitete Klasse und gibt sie
dem Basis-Konstruktor als Argument:

```cpp
class Uart final : public Device {
public:
    Uart(UartPort port, std::uint32_t baud) : Device{window_for(port)}, baud_{baud} {
        // Device ist fertig: hier ist alles Geraetespezifische erlaubt
    }
private:
    static constexpr auto window_for(UartPort port) -> RegisterWindow;
};
```

`window_for` ist `static`, weil sie vor dem Konstruktor von `Device` läuft
und deshalb kein Member von `Uart` anfassen darf. `Device` hat danach keine
virtuelle Funktion mehr. Was nur `Uart` tun kann, steht im Rumpf des
`Uart`-Konstruktors; der läuft, wenn die Basis fertig ist. Das funktioniert,
solange nichts davon scheitern kann.

**Variante 2, `after-factory`: Zwei Phasen, aber versteckt.** Wenn nach der
Konstruktion wirklich etwas Polymorphes laufen muss, das scheitern kann (hier
ein geräteabhängiger Loopback-Test), bleibt es bei zwei Schritten. Den
zweiten macht aber nicht mehr der Aufrufer, sondern eine Fabrik, und die
gibt nur fertige Objekte heraus:

```cpp
template <class D, class... Args>
[[nodiscard]] static auto create(Args&&... args) -> std::optional<D> {
    D dev(std::forward<Args>(args)...);
    if (!dev.start()) return std::nullopt;   // jetzt ist probe() polymorph
    return std::optional<D>{std::move(dev)};
}
```

`start()` ist der gemeinsame Ablauf, der früher `init()` hieß, und ruft die
virtuelle `probe()` auf. Beide sind privat, der Konstruktor von `Uart` auch
(`friend class Device`). Damit gibt es außerhalb von `create` kein
ungestartetes `Uart`. Ausgabe:

```text
  Device: Takt fuer 0x40011000 eingeschaltet
  Uart: Loopback bei 115200 Baud ok
  [0x40011000] 'start' gesendet
  Device: Takt fuer 0x40004400 eingeschaltet
  Uart: Loopback bei 9600 Baud ohne Antwort
  usart2: kein Geraet, nichts zu senden
```

Sprachmittel: variadische Templates und `std::forward` (C++11),
`std::optional`, `[[nodiscard]]` und `std::is_base_of_v` (C++17). Kein Heap:
Das Objekt liegt im `optional`. Dafür muss `D` verschiebbar sein, deshalb
hat `Device` einen geschützten `= default`-Move-Konstruktor. Wer stattdessen
`std::unique_ptr<D>` zurückgibt, braucht keinen Move, aber dynamische
Allokation.

Entscheidungsregel: Zuerst Variante 1. Variante 2 nur, wenn nach der
Konstruktion etwas Polymorphes laufen muss **und** scheitern kann. Kann es
nicht scheitern und ist nur abgeleitet, gehört es in den Konstruktor der
abgeleiteten Klasse.

Frage im Seminar: In `before` hat `Uart` einen Member `base_addr_`. Was
stünde darin, wenn der Aufruf im Konstruktor von `Device` doch bei
`Uart::region()` ankäme?

## Übung

Pfad: [`exercises/04-types-invariants`](../../exercises/04-types-invariants/). Aufgabenstellung in
[`task.md`](../../exercises/04-types-invariants/task.md), Startpunkt in
[`start/`](../../exercises/04-types-invariants/start/main.cpp).

Ein PWM-Ausgang mit öffentlichen Feldern, `init()` und `int` für alles. Drei
der vier Ausgaben sind falsch. Du baust ihn so um, dass die Regeln aus dem
Kommentar im Typ stehen.

## Stolpersteine

**Ein Konstruktor ohne Exceptions kann nicht scheitern.** Er hat keinen
Rückgabewert. Wenn eine Invariante von Laufzeitwerten abhängt, die falsch
sein können (eine Hardware antwortet nicht, eine Konfigurationsdatei ist
kaputt), braucht man eine Fabrikfunktion, die ein „vielleicht ein Objekt“
zurückgibt. Das ist Baustein 05. Hier gilt: Zuerst prüfen, ob sich der
Fehler mit einem Typ ganz verhindern lässt, wie bei `Baud`.

**`enum class` ist nicht vollständig geschützt.** `static_cast<Baud>(7)`
kompiliert und erzeugt einen Wert, der keinem Enumerator entspricht. Wer
Werte aus Registern oder Dateien in ein `enum class` umwandelt, muss sie
vorher prüfen.

**`explicit` vergessen.** Ohne `explicit` wird `Channel` still aus einem
`int` konstruiert, und `configure(8, 1)` kompiliert wieder. Konstruktoren
mit einem Parameter sind `explicit`, es sei denn, die Umwandlung ist
gewollt.

**`const` an der Oberfläche.** Eine `const`-Funktion, die einen `int*` auf
ein Member zurückgibt, kompiliert nicht. Eine, die einen in einem Member
gespeicherten Zeiger zurückgibt, kompiliert. `const` schützt das Objekt,
nicht das, worauf es zeigt.

**`mutable` ist eine Ausnahme mit Begründung.** Für eine Sperre, die eine
`const`-Funktion braucht, oder einen Zwischenspeicher, der die Invariante
nicht berührt. Nicht, um einen Compilefehler loszuwerden.

**Getter und Setter für jedes Feld sind öffentliche Felder mit mehr
Schreibarbeit.** Wenn jeder Setter jeden Wert annimmt, schützt er keine
Invariante.

**Virtuelle Aufrufe im Konstruktor und im Destruktor.** Beide sind nicht
polymorph: im Konstruktor, weil der abgeleitete Teil noch nicht existiert,
im Destruktor der Basis, weil er schon zerstört ist. Indirekt gilt das auch:
Ruft der Basis-Konstruktor eine nicht-virtuelle Funktion auf, die ihrerseits
virtuell aufruft, passiert dasselbe, nur schwerer zu sehen.

**CRTP hilft nicht.** `static_cast<Derived*>(this)->region()` im
Basis-Konstruktor ruft zwar die abgeleitete Funktion auf, aber auf einem
Objekt, das noch nicht konstruiert ist. Das ist undefined behavior, sobald
sie einen Member liest.

**`std::make_unique` und `optional::emplace` sehen private Konstruktoren
nicht.** Die Fabrik muss selbst konstruieren (wie in `after-factory`) oder
einen Passkey-Typ übergeben, den nur sie erzeugen kann.

## Diskussionspunkte

**„Getter und Setter für alles, das ist Objektorientierung.“** Kapselung
heißt nicht, Felder hinter Funktionen zu verstecken, sondern dafür zu
sorgen, dass das Objekt nur gültige Zustände annimmt. Ein Typ ohne
Invariante darf ein `struct` mit öffentlichen Feldern sein, und das ist
ehrlicher.

**„Das sind doch alles nur `int`s, das kostet Laufzeit.“** `Channel` ist so
groß wie ein `int` und wird genauso übergeben. `std::chrono::milliseconds`
ist ein `long long`. Nachprüfbar im Compiler Explorer: Eine Funktion
`f(Channel, Gain)` erzeugt bei GCC 13 mit `-O2` denselben Code wie
`f(int, int)`, beide Werte kommen im Register (geprüft unter Linux, x86-64;
für die Microsoft-x64-ABI erwartet, weil Strukturen von 4 Bytes im Register
übergeben werden, aber nicht nachgesehen).

**„Unsere Register-Strukturen müssen so bleiben.“** Ja. Eine Struktur, die
ein Hardware-Register abbildet, hat keine Invariante, die der Code
herstellen könnte. Die Invariante gehört eine Schicht darüber, in den Typ,
der das Register benutzt.

**„Wir brauchen `init()`, weil die Basis im Konstruktor virtuell aufrufen
muss.“** Das Problem ist echt, die Lösung nicht. `init()` verschiebt die
Invariante vom Typ in die Disziplin jedes Aufrufers. Mit Variante 1 braucht
die Basis den virtuellen Aufruf nicht mehr, mit Variante 2 macht die Fabrik
den zweiten Schritt, und zwar immer. Wer ein `Uart` in der Hand hat, hat
ein gestartetes. Siehe `d-virtual-in-constructor`.

**Die Abschlussfrage für den Baustein:** Such in deinem Projekt eine Klasse
mit `init()`. Was passiert, wenn man sie vorher benutzt, und wo steht das?
