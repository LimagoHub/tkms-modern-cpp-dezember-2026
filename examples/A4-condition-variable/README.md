# A4 condition_variable (Anhang)

Herkunft: `Tag3_01CondVar` aus dem Kurs 2021, überarbeitet.

## Worum es geht

Ein Thread soll warten, bis ein anderer etwas liefert. Ohne
Bedingungsvariable bleibt nur Polling: nachschauen, schlafen, wieder
nachschauen. Das kostet Latenz, wenn das Intervall groß ist, und CPU, wenn es
klein ist. `std::condition_variable` (C++11) lässt den Thread schlafen, bis
jemand ihn weckt.

## Die Denkumstellung

Mutex, Daten und Bedingung gehören zusammen. Wer sie als drei globale
Variablen führt, muss überall dieselbe Disziplin einhalten. Als Klasse mit
`push`, `pop` und `close` gibt es nur einen Ort, an dem die Regeln stehen.
Das ist Baustein 04 (Invarianten) angewendet auf Nebenläufigkeit.

## Beispiele

Pfad: [`before`](before/main.cpp), [`after`](after/main.cpp)

`before`: Ein Erzeuger stellt alle 30 ms einen Frame ein, der Konsument
schaut alle 50 ms nach. Frames warten bis zu 50 ms.

`after`: `FrameQueue` mit `condition_variable`. Frames werden nach einigen
Mikrosekunden verarbeitet. `pop()` gibt `std::optional` (C++17) zurück: leer
heißt "geschlossen und abgearbeitet", der Konsument endet sauber.

Das Original von 2021 endete nie: Der Konsument lief in einer
Endlosschleife, `main` wartete auf ihn, und der Erzeuger wurde nie
`join`ed. `close()` ist die Antwort darauf.

**Frage an dich:** Warum steht im `wait` ein Prädikat, wenn doch nur geweckt
wird, wenn etwas da ist?

## Übung

Keine. Anhang zum Nachlesen.

## Stolpersteine

- `wait` immer mit Prädikat. Spurious Wakeups sind erlaubt, und ein
  `notify`, das vor dem `wait` kommt, geht sonst verloren.
- `wait` braucht `unique_lock`, nicht `lock_guard`: Es muss die Sperre
  während des Wartens freigeben.
- Ohne Ende-Signal (`close`, `done`) kann der Konsument nie aufhören.
- `notify` außerhalb der Sperre ist erlaubt und erspart dem Geweckten ein
  sofortiges Wieder-Blockieren. Die Änderung an den Daten muss aber unter der
  Sperre passieren.
- Die Warteschlange ist unbegrenzt (`deque`). Ist der Konsument langsamer als
  der Erzeuger, wächst sie ohne Ende. Mit fester Kapazität braucht es eine
  zweite Bedingung ("nicht voll").

## Diskussionspunkte

- Ohne dynamische Allokation: dieselbe Klasse mit einem Ringpuffer fester
  Größe statt `deque`. Das Muster ändert sich nicht.
- Das RTOS hat Queues und Semaphoren. Wo ist die Standardfassung besser, wo
  nicht? (Portabilität und Prüfbarkeit auf dem Host gegen Determinismus und
  ISR-Tauglichkeit auf dem Ziel.)
