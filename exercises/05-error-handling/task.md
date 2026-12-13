# Übung 05: In den Flash schreiben, ohne etwas offen zu lassen

**Ausgangslage.** `flash.hpp` simuliert eine Flash-Schicht im C-Stil. Ein
Schreibvorgang beginnt mit `flash::begin(slot)` und muss mit genau einem
`flash::commit` oder `flash::abort` enden. Solange er läuft, muss die
Bus-Sperre gehalten werden (`flash::bus_lock` / `flash::bus_unlock`). Die
Schicht zählt gehaltene Sperren und offene Schreibvorgänge.

`save_records` in `start/main.cpp` schreibt mehrere Datensätze in einen
Slot. `main` probiert drei Fälle: Slot 1 klappt, Slot 2 ist belegt, in
Slot 3 ist ein Datensatz ungültig. Die Ausgabe endet mit:

```text
Sperren gehalten: 1, offene Schreibvorgaenge: 1, festgeschrieben: 1
```

**Aufgabe, in vier Schritten:**

1. Finde durch Lesen die beiden Fehlerpfade, die etwas offen lassen, und
   was jeweils offen bleibt.
2. Schreib eine RAII-Klasse `BusLock` und eine RAII-Klasse
   `FlashTransaction`. Die Transaktion beginnt im Konstruktor. Wird sie
   nicht ausdrücklich mit `commit()` festgeschrieben, bricht der Destruktor
   sie mit `flash::abort` ab.
3. Schreib `save_records` damit neu. Kein `bus_unlock`, kein `abort` mehr in
   der Funktion. Den Fehler gibst du als `enum class` zurück.
4. Prüf, dass das Ergebnis endet mit:

```text
Sperren gehalten: 0, offene Schreibvorgaenge: 0, festgeschrieben: 1
```

**Zusatz für Schnelle:**

- Schreib eine zweite Fassung mit Exceptions: Der Konstruktor von
  `FlashTransaction` wirft, wenn der Slot belegt ist, `write` wirft bei einem
  ungültigen Datensatz. Wird der Destruktor aufgerufen, wenn der Konstruktor
  wirft? Muss er?
- Warum ruft der Destruktor `abort` auf und nicht `commit`? Was wäre, wenn
  `flash::commit` selbst scheitern könnte?
- In welcher Reihenfolge werden Sperre und Transaktion freigegeben, und
  warum ist das die richtige?

## Bauen

`start/` in CLion öffnen (*File → Open*, das Verzeichnis `start` wählen) und mit
dem Preset `mingw-debug` bauen. Erst lesen, dann bauen (Schritt 1).
