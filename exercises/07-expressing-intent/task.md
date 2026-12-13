# Übung 07: Ein Ereignisprotokoll auswerten

**Ausgangslage.** `start/main.cpp` wertet das Ereignisprotokoll eines
Geräts aus. Das Protokoll liegt in einem Ringspeicher mit 10 Plätzen, davon
sind die ersten 8 gültig, dahinter stehen Reste eines älteren Durchlaufs.
Jedes `Event` hat einen Zeitstempel, einen Code (Bit 15 heißt Fehler) und
bei Fehlern eine Ausfallzeit. Vier Funktionen nehmen Zeiger und Anzahl und
laufen mit Indexschleifen darüber:

```text
Fehler:        2
Ausfallzeit:   55 ms
zeitlich sortiert: ja
letzter Fehler: Index 8
```

**Aufgabe, in vier Schritten:**

1. Ein Ergebnis ist falsch. Finde es, ohne den Code zu ändern, und erkläre,
   warum das Programm trotzdem nicht abstürzt.
2. Ersetze das C-Array durch `std::array<Event, 10>` (C++11). Die
   Funktionen nehmen statt Zeiger und Anzahl eine `Span<const Event>` aus
   `span.hpp`, und `main` übergibt nur den gültigen Teil (`first(8)`).
3. Ersetze jede Schleife durch einen Algorithmus mit Lambda (C++11):
   `count_if`, `accumulate`, `is_sorted`, `find_if`. Die Fehlerbedingung
   steht an genau einer Stelle.
4. Für `last_error`: Suche rückwärts mit `find_if` über
   `std::reverse_iterator`. Achte darauf, worauf `base()` zeigt.

Richtig ist:

```text
Fehler:        2
Ausfallzeit:   55 ms
zeitlich sortiert: ja
letzter Fehler: Index 3
```

**Zusatz für Schnelle:**

- Lösche in `main` das `first(8)` und übergib den ganzen Speicher. Welche
  Ergebnisse ändern sich? Was sagt das über den Wert einer Sicht, die ihre
  Länge mitbringt?
- Schreib `last_error` noch einmal als Schleife, diesmal richtig. Welche
  Fassung würdest du im Review lieber lesen?
- Lässt sich die Lösung mit `-std=c++11` übersetzen? Wenn nein, was fehlt?

## Bauen

`start/` in CLion öffnen (*File → Open*, das Verzeichnis `start` wählen) und mit
dem Preset `mingw-debug` bauen. Erst lesen und das falsche Ergebnis suchen,
dann bauen (Schritt 1).
