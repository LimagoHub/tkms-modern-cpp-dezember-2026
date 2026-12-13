# 08-undefined-behavior

## Worum es geht

Ein Telemetrie-Modul im C++98-Stil zählt die Laufzeit, kodiert ein
Kurztelegramm und bestimmt einen Grenzwert. Im Debug-Build stimmen alle
drei Werte, im Release-Build keiner. Jede der drei Funktionen enthält eine
andere Art undefined behavior.

## Die Denkumstellung

Nicht *was macht der Compiler daraus*, sondern *was garantiert der
Standard*. Ein Programm, das nur im Debug-Build richtig rechnet, rechnet
nicht richtig.

## Beispiele

| Verzeichnis | Inhalt |
|---|---|
| [`start/`](start/main.cpp) | Überlaufprüfung nach der Addition, Wort über `float*` beschrieben, Referenz aus `std::max` auf ein temporäres Objekt |

## Übung

Aufgabenstellung: [`task.md`](task.md).

## Stolpersteine

Siehe [`examples/08-undefined-behavior/README.md`](../../examples/08-undefined-behavior/README.md#stolpersteine).

## Diskussionspunkte

- Welches der drei Probleme hätten eure Tests gefunden, und mit welchem
  Build laufen sie?
- Welches Werkzeug hat welches Problem gefunden? Welches hat keins
  gefunden?
