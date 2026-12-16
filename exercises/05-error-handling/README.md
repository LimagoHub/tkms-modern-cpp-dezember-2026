# 05-error-handling

## Worum es geht

Ein Schreibvorgang auf den Flash muss mit genau einem `commit` oder `abort`
enden, und solange er läuft, muss die Bus-Sperre gehalten werden. Zwei
Fehlerpfade im Ausgangscode halten sich nicht daran. Die Übung verlegt das
Aufräumen in Destruktoren.

## Die Denkumstellung

Nicht an jedem Fehlerpfad fragen, was aufzuräumen ist, sondern einmal beim
Belegen festlegen, wem die Ressource gehört. Eine Transaktion, die niemand
festgeschrieben hat, bricht ihr Destruktor ab.

## Beispiele

| Verzeichnis | Inhalt |
|---|---|
| [`start/`](start/main.cpp) | Fehlerbehandlung im C-Stil, eine Sperre und ein Schreibvorgang bleiben offen |
| [`solution/`](solution/main.cpp) | `BusLock`, `FlashTransaction`, Fehler als `enum class`, ohne Exceptions |

Alle drei nutzen die simulierte Flash-Schicht [`flash.hpp`](start/flash.hpp).

## Übung

Aufgabenstellung: [`task.md`](task.md).

## Stolpersteine

Siehe [`examples/05-error-handling/README.md`](../../examples/05-error-handling/README.md#stolpersteine).

## Diskussionspunkte

- Wie viele Zeilen von `save_records` sind in `start/` Aufräumen, wie viele
  in deiner Lösung?
- `solution/` und `solution-zusatz/` nebeneinander: Welche Fassung passt zu
  euren Projekten, und warum?
