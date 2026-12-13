# A9 Zustandsbehaftetes Funktionsobjekt mit for_each (Anhang)

## Worum es geht

Ein Funktionsobjekt kann Zustand tragen: Summe, Anzahl, Minimum. Mit
`std::for_each` lässt es sich über einen Bereich schicken, und es zählt dabei
mit. Die Frage ist, wo das Ergebnis danach liegt.

## Die Denkumstellung

- Algorithmen der Standardbibliothek nehmen Funktionsobjekte **by value**.
  Wer ein Objekt übergibt, übergibt eine Kopie. Das Original bleibt
  unverändert.
- `std::for_each` gibt das Funktionsobjekt am Ende zurück (seit C++98, seit
  C++11 per move). Der Rückgabewert ist das Objekt, das gezählt hat.
- Alternativ arbeitet der Algorithmus mit `std::ref` (C++11, `<functional>`)
  auf dem Original, oder ein Lambda captured eine lokale Variable per
  Referenz (C++11). Dann liegt der Zustand sichtbar beim Aufrufer.

## Beispiele

Pfad: [`before`](before/main.cpp), [`after`](after/main.cpp)

`before`: `SampleSum` addiert ADC-Messwerte (`int16_t`) in einen `int32_t`
und zählt sie. Das Ergebnis wird aus der lokalen Variablen gelesen, die an
`for_each` übergeben wurde. Ausgabe: `Summe: 0, Anzahl: 0`. Der Compiler
warnt nicht, denn der Code ist korrekt, nur die Annahme falsch.

`after`: dieselbe Klasse, drei Wege zum Ergebnis:

```
Rueckgabe:   Summe: 63247, Anzahl: 6, Mittel: 10541
std::ref:    Summe: 63247, Anzahl: 6, Mittel: 10541
Lambda:      Summe: 63247, Anzahl: 6
```

## Was man wissen muss

- Nur `for_each` gibt das Funktionsobjekt zurück. Andere Algorithmen
  (`transform`, `remove_if`, `find_if` …) dürfen ihr Funktionsobjekt beliebig
  oft kopieren. Zustand darin ist dort nicht verlässlich, ein Prädikat mit
  Zustand ist ein Fehler.
- Die Summe 63247 passt nicht in `int16_t`. Mit einem `int16_t`-Akkumulator
  wäre `sum += sample` eine abschneidende Konvertierung:
  implementation-defined bis C++17, seit C++20 modulo 2^16 festgelegt. Kein
  undefined behavior, aber ein falsches Ergebnis ohne Meldung.
- Für eine reine Summe ist `std::accumulate` (`<numeric>`) das passendere
  Werkzeug. Das zustandsbehaftete Funktionsobjekt lohnt sich, wenn mehrere
  Werte in einem Durchlauf entstehen: Summe, Anzahl, Minimum, Maximum.
- Der Range-for (C++11) leistet dasselbe ohne Algorithmus. Ob `for_each` mit
  Funktionsobjekt oder eine Schleife lesbarer ist, ist eine Teamfrage.

## Diskussion

Welcher der drei Wege sagt am deutlichsten, wo das Ergebnis liegt?
