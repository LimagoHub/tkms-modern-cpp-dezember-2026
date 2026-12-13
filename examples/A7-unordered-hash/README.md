# A7 unordered_map und eigene Hashfunktionen (Anhang)

Herkunft: `Tag3_2Container` aus dem Kurs 2021, neu geschrieben.

## Worum es geht

Die ungeordneten Container (`unordered_map`, `unordered_set`, C++11) brauchen
für eigene Schlüssel eine Hashfunktion und einen Gleichheitsvergleich. Die
Hashfunktion entscheidet über die Laufzeit: Landen viele Schlüssel im selben
Bucket, wird aus dem Nachschlagen in konstanter Zeit eine lineare Suche.

## Die Denkumstellung

- Ein Schlüssel ist ein Typ mit Namen, kein `tuple` mit Positionen.
  `key.bus` sagt mehr als `std::get<0>(key)`.
- Eine Hashfunktion schreibt man nicht aus dem Bauch. Wer etwas über seinen
  Schlüssel weiß (zwei Bytes), kann es ausnutzen. Wer nichts weiß, mischt die
  Einzel-Hashes mit einem bekannten Verfahren.

## Beispiele

Pfad: [`before`](before/main.cpp), [`after`](after/main.cpp)

Geräte auf zwei I2C-Bussen, Schlüssel ist (Bus, Adresse), 224 Einträge.

`before`: Schlüssel `tuple<int, int>`, Hash `hash(bus) * hash(adresse)`, wie
im Original von 2021. Mit GCC liegen alle 112 Geräte von Bus 0 im selben
Bucket: `std::hash<int>` ist bei libstdc++ die Identität, und alles mal 0 ist 0.
Mit MSVC fällt es nicht auf (1 Eintrag), weil `std::hash<int>` dort FNV-1a ist.

`after`: `struct BusAddress` mit `operator==`, Hash `(bus << 8) | adresse`,
das ist für diesen Schlüssel kollisionsfrei. Die Schleife nutzt structured
bindings (C++17).

**Frage an dich:** Der Fehler zeigt sich nur mit einer der beiden Toolchains.
Mit welcher wurde wohl getestet, als der Code 2021 durchging?

## Übung

Keine. Anhang zum Nachlesen.

## Stolpersteine

- Multiplizieren oder XOR der Einzel-Hashes: Multiplikation mit 0 löscht
  alles, XOR macht (a, b) und (b, a) gleich und (a, a) zu 0. Das übliche
  Mischmuster ist `seed ^= h + 0x9e3779b9 + (seed << 6) + (seed >> 2)`
  (bekannt als `hash_combine` aus Boost, nicht im Standard).
- `std::hash` ist nicht portabel und nicht stabil: andere Bibliothek, andere
  Werte. Nie Hashwerte speichern oder übertragen.
- Elemente eines `unordered_set` sind `const`. Wer einen Teil des Schlüssels
  ändern will, muss entfernen und neu einfügen. Das Original von 2021
  "änderte" Elemente in einer Kopie (`for (auto y : set)`) und merkte es nicht.
- Hash und `==` müssen zusammenpassen: Gleiche Schlüssel brauchen gleiche
  Hashes.
- Jedes Einfügen kann allozieren und ein Rehash kann alle Iteratoren
  ungültig machen. Ohne Heap sind die Standardcontainer hier keine Option.

## Diskussionspunkte

- `std::map` (Baum, geordnet) oder `std::unordered_map` (Hash)? Bei
  wenigen hundert Einträgen ist ein sortierter `std::vector` oder
  `std::array` mit Binärsuche oft schneller als beide und braucht keine
  Einzelallokationen.
