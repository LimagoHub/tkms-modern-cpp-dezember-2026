# 10-cpp17-delta

## Worum es geht

Ein Telemetrie-Protokoll im C++14-Stil: Kopf prüfen, Nutzdatengröße
bestimmen, Statistik führen, Antwort big-endian schreiben. Es funktioniert.
Die Übung bringt es auf C++17, ohne dass sich die Ausgabe ändert.

## Die Denkumstellung

Nicht *was ist neu in C++17*, sondern *was steht noch im Kommentar, das
jetzt in den Code kann*.

## Beispiele

| Verzeichnis | Inhalt |
|---|---|
| [`start/`](start/main.cpp) | `bool` plus Ausgabeparameter, tag dispatch, `std::pair`, `/* fallthrough */`, `static const`, verschachtelte Namespaces |

## Übung

Aufgabenstellung: [`task.md`](task.md).

## Stolpersteine

Siehe [`examples/10-cpp17-delta/README.md`](../../examples/10-cpp17-delta/README.md#stolpersteine).

## Diskussionspunkte

- Welche Änderung hat einen Fehler sichtbar gemacht, welche nur Schreibarbeit gespart?
- Welche davon gehen mit eurer ältesten Toolchain?
