# 01-ownership-raii

## Worum es geht

Eine Funktion im klassischen Stil holt zwei Ressourcen, ein Messgerät und eine
Datei, und gibt sie an jedem Ausgang von Hand frei. An einem Ausgang fehlt
eine Freigabe. Die Übung stellt die Funktion auf Besitzer-Typen um, bis sie
keine einzige Freigabe mehr enthält.

## Die Denkumstellung

Schritt 1 (den Fehler durch Lesen finden) dauert länger als Schritt 3 (die
Umstellung). In der neuen Fassung gibt es Schritt 1 nicht mehr: Es gibt keine
Ausgänge mehr, an denen man etwas vergessen kann.

## Beispiele

| Verzeichnis | Inhalt |
|---|---|
| [`start/`](start/main.cpp) | Ausgangscode, klassischer Stil, ein Fehlerausgang lässt etwas offen |
| [`solution/`](solution/main.cpp) | Lösung mit `DevicePtr` und `FilePtr` |
| [`solution-zusatz/`](solution-zusatz/main.cpp) | Lösung Zusatz 2: eigene RAII-Klasse für einen `int`-Deskriptor |
| [`start-stapel/`](start-stapel/stapel.hpp) | Aufgabe 2: Gerüst für einen Stapel fester Größe mit Testtreiber |
| [`solution-stapel/`](solution-stapel/stapel.hpp) | Lösung Aufgabe 2: `Stack<T, Size>` auf `std::array`, `StapelException`, Rule of five |

## Übung

Aufgabenstellung: [`task.md`](task.md).

## Stolpersteine

Siehe [`examples/01-ownership-raii/README.md`](../../examples/01-ownership-raii/README.md#stolpersteine).

## Diskussionspunkte

- Wie lange hat Schritt 1 gedauert, wie lange Schritt 3?
- Wie viele Zeilen ändern sich beim vierten Fehlerausgang, alt gegen neu?
- Aufgabe 2: Welche der fünf Spezialfunktionen braucht der Stapel wirklich?
  Mit `std::array` als Member würde die Rule of zero genügen, bis auf eine
  Kleinigkeit: Ohne eigenen Move behält die Quelle ihren alten Index.
