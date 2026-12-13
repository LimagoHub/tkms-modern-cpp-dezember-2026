# Übung 09: Zwei Kanäle, eine Sperre, ein vergessener Thread

**Ausgangslage.** `start/main.cpp` ist eine Messwerterfassung mit zwei
Kanälen, geschrieben gegen die Betriebssystem-API in `start/os_api.hpp`
(sie steht für pthread, Win32 oder ein RTOS und bleibt unverändert):

- `log_event` schreibt ein Ereignis ins Protokoll und sperrt dafür von
  Hand, mit 20 ms Zeitablauf.
- `sample_channel` läuft je Kanal in einem eigenen Thread, zählt eine
  Million Messwerte im gemeinsamen Zähler `g_total` und meldet viermal ein
  Ereignis.
- `run_acquisition` startet die Kanäle und sammelt sie ein. Ist Kanal 2
  nicht bereit, kehrt sie mit `-2` zurück.

Die Ausgabe (die Zahl der Messwerte ändert sich bei jedem Lauf):

```text
Selbsttest: -1 (erwartet -1, Code ungueltig)
Lauf 1: 0, Messwerte 1088209 (erwartet 2000000)
Lauf 1: Ereignisse 0 protokolliert, 8 verloren (erwartet 8, 0)
Lauf 2: -2 (Kanal 2 nicht bereit), offene Thread-Handles: 1 (erwartet 0)
```

**Aufgabe, in vier Schritten:**

1. Erkläre jede der drei falschen Zeilen. Wo im Code liegt die Ursache?
2. Mach aus dem Protokoll eine Klasse `EventLog` mit `std::mutex` und
   `std::lock_guard`. Der Selbsttest muss weiter `abgelehnt` liefern, danach
   müssen alle 8 Ereignisse ankommen.
3. Sorge dafür, dass die Messwerte stimmen. Überlege zuerst, ob der Zähler
   überhaupt geteilt werden muss.
4. Ersetze `os_thread_create` und `os_thread_join` durch `std::thread`.
   Auch auf dem Fehlerpfad darf kein Thread liegen bleiben. Ein bloßes
   `std::thread` reicht dafür nicht. Warum?

Am Ende soll `os_api.hpp` nicht mehr eingebunden sein.

**Zusatz für Schnelle:**

- Mach `g_total` zu einem `std::atomic<unsigned long>` statt die Zähler zu
  trennen. Stimmt das Ergebnis? Miss die Laufzeit beider Fassungen mit
  `std::chrono::steady_clock` (Anhang A1) im Release-Build.
- Was passiert, wenn du in `EventLog::add` eine andere Methode aufrufst,
  die ebenfalls sperrt?

## Bauen

`start/` in CLion öffnen (*File → Open*, das Verzeichnis `start` wählen) und
mit dem Preset `mingw-debug` bauen. Die Fehler zeigen sich in beiden Builds.
