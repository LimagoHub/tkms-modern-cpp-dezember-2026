# 03-move

## Worum es geht

Ein Geräte-Handle ist nicht kopierbar und wandert deshalb als Zeiger durchs
Programm. Ein Deskriptor bleibt offen, weil auf einem Fehlerpfad das
`delete` fehlt. Die Übung macht das Handle verschiebbar und stellt auf Werte
um.

## Die Denkumstellung

Nicht kopierbar heißt nicht unbeweglich. Wer den Besitz weitergeben kann,
braucht keinen Zeiger mehr, und der Besitz steht in der Signatur statt im
Kommentar.

## Beispiele

| Verzeichnis | Inhalt |
|---|---|
| [`start/`](start/main.cpp) | Handle im C++98-Stil, Zeiger, `new`/`delete`, ein Deskriptor bleibt offen |
| [`solution/`](solution/main.cpp) | Verschiebbares Handle, Werte, Rule of Zero im `Bus` |

Beide nutzen die simulierte Geräteschicht [`device.hpp`](start/device.hpp).

## Übung

Aufgabenstellung: [`task.md`](task.md).

## Stolpersteine

Siehe [`examples/03-move/README.md`](../../examples/03-move/README.md#stolpersteine).

## Diskussionspunkte

- Wo stand in `start/`, dass `Bus::attach` den Besitz übernimmt? Wo steht es
  in deiner Lösung?
- Wie viele Moves entstehen, bis ein Handle im `vector` des Busses liegt?
  Erst vermuten, dann mit einem Zähler nachprüfen.
