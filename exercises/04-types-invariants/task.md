# Übung 04: Ein PWM-Ausgang mit Invariante

**Ausgangslage.** `PwmOutput` in `start/main.cpp` ist eine Struktur mit
öffentlichen Feldern und einer Funktion `init(channel, period_us)`. Die
Regeln stehen im Kommentar: Kanal 0 bis 3, Periode größer 0, Puls nicht
länger als die Periode, vor der Benutzung `init()`.

`main` konfiguriert vier Ausgänge. Die Ausgabe ist:

```text
  Kanal 2: Periode 1000 us, Puls 400 us, Tastgrad 40 %
  Kanal 1: Periode 500 us, Puls 800 us, Tastgrad 160 %
  Kanal 0: Periode 0 us, Puls 0 us, Tastgrad 0 %
  Kanal 0: Periode 1000 us, Puls 600 us, Tastgrad 60 %
```

**Aufgabe, in vier Schritten:**

1. Finde durch Lesen für jede der drei falschen Zeilen die Regel, die
   verletzt ist, und die Stelle, an der es passiert.
2. Ersetze `init()` durch einen Konstruktor. Ein `PwmOutput`, der existiert,
   ist konfiguriert.
3. Gib Kanal und Zeit eigene Typen: ein `enum class` für den Kanal (C++11),
   `std::chrono::microseconds` für die Periode (C++11). Vertauschte
   Argumente sollen nicht mehr kompilieren.
4. Mach die Felder privat. Lesen geht über `const`-Funktionen, `report`
   nimmt `const PwmOutput&`. Ändern geht nur über Funktionen, die die
   Regeln einhalten. Ein Tastgrad über 100 % wird abgelehnt, eine neue
   Periode lässt den Tastgrad in Prozent gleich.

`main` darfst du dafür umschreiben. Die Absicht der Aufrufer soll erhalten
bleiben: Lüfter 40 %, LED heller, Motor mit 20 µs Periode und 50 %,
Heizung 30 % bei halbierter Periode.

**Zusatz für Schnelle:**

- Welche der drei Regeln kannst du mit Typen ganz verhindern, welche nur zur
  Laufzeit prüfen? Was macht dein Konstruktor, wenn die Periode 0 ist?
- Speichere statt der Pulsdauer den Tastgrad. Welche Regel muss dann gar
  nicht mehr geprüft werden?

## Bauen

`start/` in CLion öffnen (*File → Open*, das Verzeichnis `start` wählen) und mit
dem Preset `mingw-debug` bauen. Erst lesen, dann bauen (Schritt 1).
