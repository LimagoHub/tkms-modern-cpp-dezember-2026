# A5 weak_ptr (Anhang)

Herkunft: `Tag1_07WeakPointer` aus dem Kurs 2021, neu geschrieben.

## Worum es geht

`shared_ptr` heißt Miteigentum: Jeder Halter verlängert die Lebensdauer.
Manche Stellen wollen ein Objekt aber nur *kennen*, solange es lebt, ohne es
am Leben zu halten: ein Cache, eine Liste von Beobachtern, der Rückverweis
vom Kind auf den Elternteil. Dafür gibt es `weak_ptr` (C++11).

## Die Denkumstellung

Zu jeder Referenz auf ein geteiltes Objekt gehört die Frage aus Baustein 01:
Besitzt diese Stelle, oder beobachtet sie nur? Besitzen heißt `shared_ptr`,
beobachten heißt `weak_ptr`. Ein roher Zeiger beantwortet die Frage nicht.

## Beispiele

Pfad: [`before`](before/main.cpp), [`after`](after/main.cpp)

`before`: `open_device` legt geöffnete Geräte in einen Cache aus
`shared_ptr`. Zwei Benutzer teilen sich COM3, das ist gewollt. Wenn beide
fertig sind, bleibt COM3 trotzdem offen, bis zum Programmende. Der Cache ist
ein heimlicher Miteigentümer.

`after`: Der Cache hält `weak_ptr`. Wenn der letzte Benutzer loslässt, wird
COM3 geschlossen. Der nächste `open_device` öffnet neu.

**Frage an dich:** Wer schließt in `before` COM3, und wann?

## Übung

Keine. Anhang zum Nachlesen.

## Stolpersteine

- `if (!w.expired()) { auto p = w.lock(); ... }` sind zwei Schritte. Dazwischen
  kann ein anderer Thread den letzten `shared_ptr` loslassen, und `p` ist leer.
  Richtig ist ein Schritt: `if (auto p = w.lock()) { ... }`. Das Original von
  2021 hatte die zweistufige Form.
- Abgelaufene Einträge bleiben im Cache stehen (leere `weak_ptr`). Bei vielen
  verschiedenen Schlüsseln muss jemand aufräumen.
- Mit `make_shared` liegen Objekt und Kontrollblock in einer Allokation. Das
  Objekt wird beim letzten `shared_ptr` zerstört, der Speicher aber erst frei,
  wenn auch der letzte `weak_ptr` weg ist. Bei großen Objekten und langlebigen
  `weak_ptr` kann das zählen.
- Der zweite klassische Fall sind Zyklen: Eltern halten Kinder per
  `shared_ptr`, Kinder die Eltern per `shared_ptr`, und keiner wird je
  freigegeben. Der Rückverweis gehört in einen `weak_ptr` (oder, wenn die
  Eltern die Kinder sicher überleben, in einen rohen Zeiger oder eine Referenz).

Der Cache aus `after` und der `make_shared`-Fall im Bild. Jeder `shared_ptr` und jeder `weak_ptr` besteht aus zwei Zeigern, auf das Objekt und auf den Kontrollblock. Gezeichnet ist nur der zum Kontrollblock.

```mermaid
flowchart LR
    subgraph benutzt["solange COM3 benutzt wird"]
        direction LR
        a["a : shared_ptr"] --> cb
        b["b : shared_ptr"] --> cb
        w["cache[COM3] : weak_ptr"] -.-> cb
        subgraph blk1["make_shared: ein Block"]
            cb["Kontrollblock<br/>use_count 2, weak 1"]
            d["Device COM3<br/>offen"]
        end
    end
    subgraph danach["nach dem letzten shared_ptr"]
        direction LR
        w2["cache[COM3] : weak_ptr"] -.-> cb2
        subgraph blk2["Block noch belegt"]
            cb2["Kontrollblock<br/>use_count 0, weak 1"]
            d2["Device COM3<br/>zerstört, close gelaufen"]
        end
    end
    benutzt ~~~ danach
```

Links halten `a` und `b` das Gerät, der Cache zählt nur mit. Rechts ist der letzte `shared_ptr` weg: `Device` ist zerstört, COM3 geschlossen, aber der Speicherblock bleibt belegt, bis auch der `weak_ptr` im Cache verschwindet. Mit `std::shared_ptr<Device>(new Device(...))` wären Objekt und Kontrollblock zwei Allokationen, und der Speicher des Objekts würde sofort frei. Die Zählerstände sind die Sicht des Standards (`use_count()`); wie eine Implementierung den weak-Zähler intern führt, ist ihre Sache.

## Diskussionspunkte

- Braucht ihr geteiltes Eigentum überhaupt? Oft gibt es einen klaren
  Besitzer, und die anderen bekommen eine Referenz. Dann ist weder
  `shared_ptr` noch `weak_ptr` nötig (siehe die `shared_ptr`-Argumente in
  Baustein 01).
