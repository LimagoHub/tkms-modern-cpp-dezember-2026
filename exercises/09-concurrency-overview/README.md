# 09-concurrency-overview

## Worum es geht

Eine Messwerterfassung im C++98-Stil, geschrieben gegen eine simulierte
Betriebssystem-API ([`start/os_api.hpp`](start/os_api.hpp)). Zwei
Kanal-Threads zählen Messwerte und schreiben Ereignisse in ein Protokoll.
Drei Dinge gehen schief: Der Zähler verliert Messwerte, das Protokoll
bleibt nach einem Selbsttest gesperrt, und ein Fehlerpfad lässt einen
Thread liegen.

## Die Denkumstellung

Nicht *wo muss `unlock` hin*, sondern *wem gehören die Daten*. Was nur ein
Thread sieht, braucht keine Sperre. Was geteilt wird, hat seine Sperre im
selben Objekt. Wer einen Thread startet, besitzt ihn.

## Beispiele

| Verzeichnis | Inhalt |
|---|---|
| [`start/`](start/main.cpp) | `volatile`-Zähler für beide Kanäle, `lock`/`unlock` von Hand mit Fehlerpfad, `os_thread_join` fehlt im Fehlerpfad |
| [`solution/`](solution/main.cpp) | Zähler pro Kanal, `EventLog` mit `lock_guard`, `JoiningThread` |

## Übung

Aufgabenstellung: [`task.md`](task.md).

## Stolpersteine

Siehe [`examples/09-concurrency-overview/README.md`](../../examples/09-concurrency-overview/README.md#stolpersteine).

## Diskussionspunkte

- Welcher der drei Fehler wäre in euren Tests aufgefallen?
- Wo in eurem Code steht, welche Sperre welche Daten schützt?
