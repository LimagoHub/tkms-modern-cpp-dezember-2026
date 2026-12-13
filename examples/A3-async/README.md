# A3 async und future (Anhang)

Herkunft: `Tag2_05Future` aus dem Kurs 2021, überarbeitet.

## Worum es geht

Ein Thread, der ein Ergebnis liefern soll, braucht einen Rückweg. Klassisch
sind das globale Variablen oder ein Zeiger auf Speicher des Aufrufers, dazu
ein Flag für "fertig" und eins für "Fehler". Wann gelesen werden darf, regelt
die Reihenfolge im Code, nicht der Typ.

`std::async` und `std::future` (C++11) machen den Rückweg zu einem Objekt:
Das `future` ist das versprochene Ergebnis. `get()` wartet, liefert den Wert
oder wirft die Exception, die im Thread geworfen wurde.

## Die Denkumstellung

Ein Ergebnis aus einem anderen Thread ist ein Wert mit Eigentümer, genau wie
in Baustein 02. Das `future` besitzt ihn, und `get()` übergibt ihn (einmal,
danach ist das `future` leer).

## Beispiele

Pfad: [`before`](before/main.cpp), [`after`](after/main.cpp)

`before`: Prüfsumme über einen Puffer, Ergebnis in globalen Variablen.
Lesen vor `join()` ist ein Data Race, also undefined behavior; dass dabei
meist `0` herauskommt, beweist nichts. Fehler sind ein `bool` ohne Grund.

`after`: Zwei `std::async`-Aufrufe, einer davon mit leerem Puffer. Die
Exception aus dem Thread kommt beim `get()` an. Danach die Falle mit dem
verworfenen `future`: zwei Aufrufe à 200 ms, die laufen sollen,
dauern zusammen gut 400 ms.

**Frage an dich:** Warum dauern die beiden "parallelen" Aufrufe am Ende so
lange wie zwei nacheinander?

## Übung

Keine. Anhang zum Nachlesen.

## Stolpersteine

- Ohne `std::launch::async` darf die Implementierung `deferred` wählen: Die
  Funktion läuft dann erst beim `get()`, im aufrufenden Thread. Wer
  Parallelität will, schreibt die Policy hin.
- Ein `future` aus `std::async` wartet in seinem Destruktor. Ein verworfener
  Rückgabewert serialisiert also alles. GCC und MSVC warnen (`nodiscard`).
  Das gilt nur für `future`s aus `std::async`, nicht für solche aus
  `std::promise` oder `std::packaged_task`.
- `get()` geht nur einmal. Für mehrere Leser gibt es `shared_future`.
- Exceptions im Thread setzen voraus, dass Exceptions im Projekt erlaubt sind.
  Mit `-fno-exceptions` ist `std::async` praktisch nicht nutzbar.
- `std::async` startet je nach Implementierung jedes Mal einen neuen Thread.
  Für viele kleine Aufgaben ist das teuer. Ein Thread-Pool gehört nicht zum
  Standard (auch nicht in C++17).

## Diskussionspunkte

- `std::async` als Ersatz für Eigenbau-Worker: wo ja, wo nein? Für einmalige
  Berechnungen ja, für langlebige Dienste mit Warteschlange nein (siehe A4).
