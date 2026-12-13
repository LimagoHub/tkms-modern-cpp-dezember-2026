# A6 Funktionsobjekte, bind und std::function (Anhang)

Herkunft: `Tag3_03Funktionsobjekte` und `Tag1_02Lamda` aus dem Kurs 2021,
überarbeitet.

## Worum es geht

C++11 hat drei Werkzeuge gebracht, um Verhalten weiterzureichen: Lambdas,
`std::bind` und `std::function`. Seit C++14 (generische Lambdas, Init-Capture)
ist `std::bind` durch Lambdas überholt. `std::function` bleibt nützlich, hat
aber Kosten, die man kennen muss.

## Die Denkumstellung

- Ein Lambda sagt, was passiert, in der Reihenfolge, in der es passiert. Ein
  verschachteltes `bind` muss man von innen nach außen lesen und die
  Platzhalter zuordnen.
- `std::function` ist Typ-Erasure: Es nimmt jeden passenden Aufrufbaren und
  vergisst dessen Typ. Das braucht man zum Speichern (Callback-Tabelle,
  Member). Zum bloßen Weiterreichen an eine Funktion reicht ein
  Template-Parameter, ohne Indirektion und ohne mögliche Allokation.

## Beispiele

Pfad: [`before`](before/main.cpp), [`after`](after/main.cpp)

`before`: Umrechnung ADC-Zählwert nach Millivolt als
`bind(shift, bind(scale, _1, 0.805664), -12.5)`. Dann sollen Ausreißer über 10
entfernt werden: `remove_if` ohne `erase`. Der Vektor hat danach immer noch
sechs Elemente: `3 7 9 22 9 31`. MSVC warnt hier sogar bei abgeschalteter
Warnstufe (C4858), GCC 13.1 nicht.

`after`: Dasselbe als Lambda, `erase(remove_if(...), end())` in einer
kleinen Hilfsfunktion mit Template-Parameter. Zum Schluss die Größen: Lambda
16 Byte, `std::function` 32 Byte (GCC) bzw. 64 Byte (MSVC); das Lambda mit
64 Byte Capture passt in keinen der beiden internen Puffer und landet auf dem
Heap.

**Frage an dich:** Was steht nach `remove_if` in den letzten drei Elementen,
und warum ist die Frage eigentlich falsch gestellt?

## Übung

Keine. Anhang zum Nachlesen.

## Stolpersteine

- `remove_if` entfernt nichts. Es schiebt die behaltenen Elemente nach vorn
  und gibt das neue Ende zurück. Der Rest hat einen gültigen, aber
  unspezifizierten Wert. Ab C++20 gibt es `std::erase_if`.
- `std::function` kann allozieren. Ab welcher Größe, ist nicht festgelegt
  (Small Buffer Optimization, GCC 16 Byte, MSVC rund 56 Byte). In
  Umgebungen ohne Heap ist das ein Ausschlussgrund.
- Ein leeres `std::function` aufzurufen wirft `bad_function_call`. Ohne
  Exceptions endet das mit `abort`.
- Lambda-Capture per Referenz (`[&]`) in einem gespeicherten Callback ist
  eine Lifetime-Falle: Der Callback überlebt die lokalen Variablen.

## Diskussionspunkte

- Callback-Tabellen ohne Heap: Funktionszeiger plus `void*`-Kontext (C-Stil),
  `std::function` mit kleinen Captures, oder ein eigenes `function_ref`
  (nicht im Standard vor C++26). Was passt zu euren Randbedingungen?
