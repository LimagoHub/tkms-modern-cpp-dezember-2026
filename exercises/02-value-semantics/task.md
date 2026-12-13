# Übung 02: Kanalkonfiguration als Wert

**Ausgangslage.** Eine Messkarte hat mehrere Kanäle. Jeder Kanal hat eine
Nummer, eine Verstärkung (`gain`), eine Nullpunktkorrektur (`offset`) und
einen Messbereich. Die Konfiguration entsteht in zwei Schritten:

```cpp
void make_channel(int id, int gain, Channel& out);        // Grundkonfiguration
void scale_range(const Range& in, int factor, Range& out); // Bereich skalieren
```

Regeln: Ohne Verstärker (`gain == 1`) ist `offset` 0, sonst `100 / gain`. Der
Messbereich ist `[-1000, 1000]` und wird mit `gain` multipliziert.

`main` konfiguriert Kanal 1 mit `gain = 4` und Kanal 2 mit `gain = 1` und gibt
beide aus. Zwei Werte in der Ausgabe sind falsch.

**Aufgabe, in drei Schritten:**

1. Bestimme nur durch Lesen, welche Werte falsch sind und warum. Erst
   danach bauen und laufen lassen.
2. Schreibe `make_channel` und `scale_range` so um, dass sie ihr Ergebnis
   per Wert zurückgeben. Keine Out-Parameter mehr.
3. Schreibe `main` so um, dass beide Kanäle `const` sind.

Richtig ist:

```text
Kanal 1: gain=4 offset=25 bereich=[-4000, 4000]
Kanal 2: gain=1 offset=0 bereich=[-1000, 1000]
```

**Zusatz für Schnelle:**

- Lass die Formel in `scale_range` unverändert, also mit `out.hi` aus
  `out.lo` berechnet. Warum ist sie in deiner Fassung trotzdem richtig?
- Lass in `make_channel` beim Anlegen per `Channel{...}` das letzte Feld weg. Was
  sagt der Compiler mit `-Wextra`? Was hätte er in der alten Fassung gesagt?

## Bauen

`start/` in CLion öffnen (*File → Open*, das Verzeichnis `start` wählen) und mit
dem Preset `mingw-debug` bauen. Erst lesen, dann bauen (Schritt 1).
