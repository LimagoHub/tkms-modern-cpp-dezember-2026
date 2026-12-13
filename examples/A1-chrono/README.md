# A1 chrono (Anhang)

Herkunft: `Tag2_01Chrono` aus dem Kurs 2021, überarbeitet.

## Worum es geht

Eine Zeitangabe als `int` hat keine Einheit. Die steht im Kommentar, im
Parameternamen oder nirgends. `std::chrono` (C++11) macht die Einheit zum
Teil des Typs: `std::chrono::milliseconds` und `std::chrono::seconds` sind
verschiedene Typen, und der Compiler rechnet um.

Das ist derselbe Gedanke wie beim roten Faden des Seminars, nur für Einheiten
statt für Ownership: Was vorher Konvention war, prüft jetzt der Typ.

## Die Denkumstellung

- Verlustfreie Umrechnung (Sekunden nach Millisekunden) passiert implizit.
- Verlustbehaftete Umrechnung (Millisekunden nach Sekunden) baut nicht. Wer
  abschneiden will, schreibt `duration_cast` und sagt es damit.
- Messen und Zeitstempel sind zwei Uhren: `steady_clock` ist monoton und dient
  zum Messen, `system_clock` ist die Wanduhr und darf springen.
- Literale `5s`, `200ms` gibt es ab C++14 (`using namespace std::chrono_literals`).

## Beispiele

Pfad: [`before`](before/main.cpp), [`after`](after/main.cpp)

`before`: `wait_for_device(int timeout)` erwartet Millisekunden, die
Konfiguration liefert Sekunden. Der erste Aufruf wartet 5 ms statt 5 s, der
dritte 0 ms, weil `200 / 1000` ganzzahlig abschneidet. Gemessen wird mit
`time()`: Sekundenauflösung, Ergebnis `0 s`.

`after`: Dieselbe Konfiguration mit `seconds` und `milliseconds`. Der Aufruf
mit Sekunden kommt als 5000 ms an, `wait_for_device(5)` baut nicht. Gemessen
wird mit `steady_clock` in `duration<double, std::milli>`.

**Frage an dich:** Wie viele Zeitparameter in deinem aktuellen Projekt tragen
ihre Einheit nur im Namen oder im Kommentar?

## Übung

Keine. Anhang zum Nachlesen.

## Stolpersteine

- `duration::count()` liefert die nackte Zahl. Wer sie früh herausholt und als
  `int` weiterreicht, verliert alles, was der Typ geleistet hat. `count()`
  gehört an die Grenze (Ausgabe, C-API), nicht in die Mitte.
- `system_clock` zum Messen: Springt die Uhr (NTP, Benutzer), wird die
  gemessene Dauer negativ oder riesig.
- `high_resolution_clock` ist bei libstdc++ ein Alias auf `system_clock`, bei
  MSVC auf `steady_clock`. Zum Messen deshalb ausdrücklich `steady_clock`.
- `operator<<` für Durations gibt es erst ab C++20.
- Die Repräsentation ist ein Ganzzahltyp mit mindestens 35 (`seconds`) bzw.
  45 Bit (`milliseconds`). Auf kleinen Zielen ist das 64 Bit Arithmetik.
  Eigene Durations mit `std::chrono::duration<std::int32_t, std::milli>` sind
  möglich, wenn der Wertebereich reicht.

## Diskussionspunkte

- Unsere Gerätetreiber erwarten Ticks, nicht Millisekunden. Eine eigene
  Duration `duration<std::uint32_t, std::ratio<1, 1000>>` oder mit dem echten
  Tick-Verhältnis drückt genau das aus.
- Gibt es auf euren Zielen überhaupt eine `steady_clock`? Auf Bare Metal
  ist `now()` oft nicht implementiert. Die Typen (`duration`) funktionieren
  trotzdem ohne Uhr.
