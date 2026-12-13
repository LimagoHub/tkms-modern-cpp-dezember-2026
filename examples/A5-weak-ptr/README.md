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

## Diskussionspunkte

- Braucht ihr geteiltes Eigentum überhaupt? Oft gibt es einen klaren
  Besitzer, und die anderen bekommen eine Referenz. Dann ist weder
  `shared_ptr` noch `weak_ptr` nötig (siehe die `shared_ptr`-Argumente in
  Baustein 01).
