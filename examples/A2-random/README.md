# A2 random (Anhang)

Herkunft: `Tag2_02Random` aus dem Kurs 2021, überarbeitet.

## Worum es geht

`rand()` hat drei Probleme: einen kleinen Wertebereich (`RAND_MAX` ist bei
MSVC und MinGW 32767), Modulo-Verzerrung bei `rand() % n`, und einen
globalen Zustand, den jede Bibliotheksfunktion mitbenutzen darf. `<random>`
(C++11) trennt drei Dinge, die bei `rand()` verschmolzen sind: Zustand
(Engine), Form (Verteilung) und Startwert (Seed).

## Die Denkumstellung

Der Zufallszustand ist ein Objekt mit Eigentümer, kein globaler Dienst. Wer
reproduzierbare Folgen braucht (Tests, Simulation), legt seine Engine mit
festem Seed an und gibt sie weiter. Niemand sonst verändert sie.

## Beispiele

Pfad: [`before`](before/main.cpp), [`after`](after/main.cpp)

`before`: Jitter für Wiederholversuche mit `rand() % 20000`. Weil 32768 nicht
durch 20000 teilbar ist, kommen die Werte 0 bis 12767 doppelt so oft vor.
Ergebnis: rund 61 % in der unteren Hälfte statt 50 %.

`after`: `mt19937` mit `uniform_int_distribution{0, 19999}`, 50 zu 50. Dazu
zwei Beobachtungen zur Reproduzierbarkeit:

- Die Engine ist vom Standard festgelegt. Der 10000. Wert von `mt19937` mit
  Default-Seed ist auf jeder Plattform 4123659995.
- Die Verteilung ist es nicht. `normal_distribution` mit gleichem Seed liefert
  mit GCC 13.1 `0.184970`, mit MSVC 19.41 `-0.886942`.

**Frage an dich:** Wo verlassen sich eure Tests auf eine "zufällige", aber
feste Folge, und auf welcher Toolchain wurde die erwartete Folge erzeugt?

## Übung

Keine. Anhang zum Nachlesen.

## Stolpersteine

- `uniform_int_distribution{a, b}` ist ein geschlossenes Intervall, `b` kommt vor.
- `std::random_device` ist nicht zwingend nichtdeterministisch. Bei MinGW
  lieferte es bis GCC 9.1 bei jedem Programmstart dieselbe Folge (nach meinem
  Kenntnisstand behoben in 9.2). `entropy()` hilft nicht, libstdc++ gibt dort
  lange 0 zurück, auch wenn die Quelle gut ist.
- `mt19937` hat rund 2,5 KB Zustand. Auf dem Stack eines kleinen Tasks ist das
  viel. `minstd_rand` hat 4 Byte, ist schwächer, für Jitter reicht es.
- `<random>` ist nicht kryptographisch. Für Schlüssel und Nonces ist es falsch.
- Eine Engine pro Thread oder mit Sperre. Gleichzeitiger Zugriff ist ein Data Race.

## Diskussionspunkte

- Tests mit erwarteten Zufallswerten: Engine-Werte sind portabel,
  Verteilungswerte nicht. Wer portable Testdaten braucht, schreibt die
  Abbildung auf den Wertebereich selbst oder prüft Eigenschaften statt Werte.
