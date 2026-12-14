# 02-value-semantics

## Worum es geht

Zwei Funktionen liefern ihr Ergebnis über Out-Parameter. Die eine verlässt
sich darauf, dass Eingabe und Ausgabe verschiedene Objekte sind, die andere
darauf, dass der Aufrufer ein Feld richtig vorbelegt hat. Beides steht
nirgends. Die Übung stellt auf Rückgabe per Wert um.

## Die Denkumstellung

Ein Ergebnis wird dort vollständig angelegt, wo es entsteht, und beim
Aufrufer `const`. Dann gibt es keine halb belegten Objekte und keine
Eingabe, die während der Berechnung überschrieben wird.

## Beispiele

| Verzeichnis | Inhalt |
|---|---|
| [`start/`](start/main.cpp) | Ausgangscode mit Out-Parametern, zwei falsche Werte |
| [`solution/`](solution/main.cpp) | Lösung mit Rückgabe per Wert, beide Kanäle `const` |

## Übung

Aufgabenstellung: [`task.md`](task.md).

## Stolpersteine

Siehe [`examples/02-value-semantics/README.md`](../../examples/02-value-semantics/README.md#stolpersteine).

## Diskussionspunkte

- Welcher der beiden Fehler wäre bei euch im Review aufgefallen?
- Wie viele Kopien von `Channel` entstehen in der Lösung? (Vermuten, dann
  mit einem Zählkonstruktor wie in `c-copy-count` nachprüfen.)
