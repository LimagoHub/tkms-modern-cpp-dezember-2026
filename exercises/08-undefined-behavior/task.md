# Übung 08: Debug richtig, Release falsch

**Ausgangslage.** `start/main.cpp` ist ein kleines Telemetrie-Modul:

- `Uptime::advance` zählt die Laufzeit in Millisekunden weiter und lehnt
  ab, wenn der Zähler überlaufen würde.
- `encode` schreibt eine Kennung in ein 32-Bit-Wort und legt dann den
  Messwert als `float` darüber. Gesendet wird das Wort.
- `main` bestimmt einen Grenzwert als den größeren von konfiguriertem Wert
  und Mindestwert.

Mit dem Preset `mingw-debug` stimmt alles:

```text
Zaehler weitergezaehlt: nein, Stand 2147483547 (erwartet nein, 2147483547)
Telegramm: 0x40000000 (erwartet 0x40000000)
Grenzwert: 30 (erwartet 30), history[7] = 7
```

**Aufgabe, in vier Schritten:**

1. Baue mit `mingw-release` und vergleiche. Welche Werte sind falsch?
   Ordne jeden einer Funktion zu, und benenne die Regel des Standards, die
   verletzt ist.
2. Lies die Warnungen des Release-Builds (`start` baut mit `-Wall -Wextra
   -Wpedantic`). Welches der drei Probleme meldet der Compiler? Baue
   zusätzlich mit `-Wstrict-aliasing=2`. Was kommt dazu?
3. Baue mit dem Preset `mingw-ubsan` und starte. Was passiert? Wo hält der
   Debugger an? Wer MSVC hat: Preset `msvc-asan`, Hinweis zur DLL in der
   README des Bausteins.
4. Beseitige alle drei Ursachen, ohne die Schnittstellen grundlos zu
   ändern. Debug und Release müssen danach dasselbe ausgeben, `mingw-ubsan`
   darf nicht mehr abbrechen.

**Zusatz für Schnelle:**

- Schreib `advance` als freie Funktion `bool advance(int& uptime_ms, int
  step_ms)` mit derselben Prüfung nach der Addition. Ist das Ergebnis im
  Release-Build jetzt richtig? Was folgt daraus für Tests?
- Welche Optimierungsstufe hat euer Auslieferungs-Build?
- Nimm `start/main.cpp` in den Compiler Explorer (x86-64 gcc 13.1, `-O2`)
  und such in `encode` den Ladebefehl für `*word`. Gibt es einen?

## Bauen

`start/` in CLion öffnen (*File → Open*, das Verzeichnis `start` wählen) und
zuerst mit `mingw-debug`, dann mit `mingw-release` bauen und laufen lassen.
