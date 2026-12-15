# 04-types-invariants

## Worum es geht

Ein PWM-Ausgang hat drei Regeln, die nur im Kommentar stehen. Jede wird in
`main` einmal verletzt, und der Compiler sagt zu keiner etwas. Die Übung
verlegt die Regeln in den Typ.

## Die Denkumstellung

Statt aufzuschreiben, was der Aufrufer beachten muss, fragt man, was er
falsch machen kann, und verhindert es: mit einem Konstruktor, mit Typen und
mit `const`.

## Beispiele

| Verzeichnis | Inhalt |
|---|---|
| [`start/`](start/main.cpp) | Öffentliche Felder, `init()`, `int` für alles, drei falsche Ausgaben |
| [`solution/`](solution/main.cpp) | Konstruktor, `enum class`, `std::chrono`, private Felder, `const` |

## Übung

Aufgabenstellung: [`task.md`](task.md).

## Stolpersteine

Siehe [`examples/04-types-invariants/README.md`](../../examples/04-types-invariants/README.md#stolpersteine).

## Diskussionspunkte

- Welche der drei Regeln hätte bei euch ein Review gefunden, und welche ein
  Test?
- Wie groß ist `PwmOutput` vorher und nachher? Erst schätzen, dann mit
  `sizeof` nachsehen.
