# godbolt: Was moderne Konstrukte kosten

Jedes Paar `NN-name-before.cpp` / `NN-name-after.cpp` enthält dieselbe
Funktion zweimal: klassisch und modern. Die Dateien haben kein `main` und
sind keine CMake-Teilprojekte. Sie sind zum Vergleichen des erzeugten Codes
da.

**Im Compiler Explorer** (godbolt.org): zwei Quellfenster nebeneinander,
in beiden *x86-64 gcc 13.1*, Optionen `-std=c++17 -O2`. Den Inhalt der
beiden Dateien einfügen und die Assembler-Ausgaben vergleichen. Wer MSVC
sehen will, nimmt *x64 msvc v19.latest* mit `/std:c++17 /O2`.

**Lokal** mit dem MinGW-GCC aus dem Kurs:

```text
g++ -std=c++17 -O2 -S -masm=intel -o 01-before.s 01-unique-ptr-before.cpp
g++ -std=c++17 -O2 -S -masm=intel -o 01-after.s  01-unique-ptr-after.cpp
```

und die beiden `.s`-Dateien in CLion vergleichen (*Compare Files*).

## Ergebnis mit GCC 13.3, `-O2`, x86-64

Geprüft unter Linux. Mit MinGW-GCC 13.1 und MSVC nicht geprüft; die
Aufrufkonvention unter Windows ist eine andere, die Register heißen also
anders, das Ergebnis des Vergleichs sollte gleich sein.

| Paar | Klassisch | Modern | Ergebnis |
|---|---|---|---|
| `01-unique-ptr` | `FILE*` mit `fclose` von Hand | `unique_ptr<FILE, FileCloser>` | Gutpfad befehlsgleich, die Sprungmarken heißen anders |
| `02-array` | C-Array, Zeiger plus Länge, Schleife | `std::array`, `std::iota`, `std::accumulate` | `sum_block` ist in beiden Fällen `mov eax, 120`, der Compiler rechnet alles aus |
| `03-count-if` | Indexschleife | `std::count_if` mit Lambda | dieselbe innere Schleife, `addl` gegen `addq`, weil `count_if` `ptrdiff_t` liefert |
| `04-strong-type` | `configure(int, int)` | `configure(Channel, Gain)` | identisch |
| `05-float-bits` | `*reinterpret_cast<uint32_t*>(&v)` (undefined behavior) | `std::memcpy` | identisch: ein `movd` |

Der Punkt von 05: Die korrekte Fassung kostet nichts. Dass die falsche hier
auch funktioniert, ist kein Argument für sie, siehe `b-strict-aliasing`.

Mit `-O0` sieht das anders aus: `unique_ptr`, `std::array` und Algorithmen
erzeugen dort Funktionsaufrufe, die bei `-O2` verschwinden. Wer Debug-Builds
ausliefert, bezahlt das. Deshalb gehört zu jedem Vergleich die
Optimierungsstufe dazu.
