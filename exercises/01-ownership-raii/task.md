# Übung 01: Messgerät ohne Cleanup-Code

**Ausgangslage.** Eine kleine C-API für ein Messgerät, wie sie in den
Projekten vorkommt:

```cpp
Device* dev_open(const char* port, int fail_at);   // 0 bei Fehler
void    dev_close(Device* d);
int     dev_read(Device* d, uint8_t* out, std::size_t n);   // < 0 bei Fehler
```

Der Parameter `fail_at` gehört zur Simulation: `0` heißt „Gerät nicht da“,
ein Wert `k` heißt „der k-te Lesezugriff scheitert“.

Die Funktion `capture(port, file, fail_at)` öffnet das Gerät, öffnet eine
Ausgabedatei und liest in einer Schleife vier Blöcke vom Gerät in die Datei.
Sie ist im klassischen Stil geschrieben. `main` ruft sie mit vier Fällen auf
und gibt am Ende aus, wie viele Geräte und Dateien noch offen sind.

**Aufgabe, in drei Schritten:**

1. Finde nur durch Lesen den Fehlerausgang, der etwas offen lässt. Erst
   danach bauen und laufen lassen. Notiere, wie lange du gesucht hast.
2. Führe für `Device*` einen Besitzer-Typ ein: einen `unique_ptr` mit eigenem
   Deleter als Funktionsobjekt. Für die Datei genauso, mit `tracked_fclose`.
3. Schreibe `capture` so um, dass kein `dev_close` und kein `tracked_fclose`
   mehr in der Funktion steht. Die letzte Zeile der Ausgabe muss
   `offen: 0 Geraete, 0 Dateien` lauten.

Die simulierte API oben in `main.cpp` bleibt unverändert.

**Zusatz für Schnelle:**

- Füge einen vierten Fehlerausgang hinzu: `fwrite` schreibt weniger als `n`
  Bytes. Wie viele Zeilen ändern sich in der alten Fassung, wie viele in
  deiner?
- Das Gerät soll nicht über einen Zeiger, sondern über einen `int`-Deskriptor
  angesprochen werden (`int dev_open_fd(...)`, `-1` bei Fehler). Warum passt
  `unique_ptr` hier nicht mehr direkt? Schreib eine kleine eigene
  RAII-Klasse. Kopieren soll nicht möglich sein.
  Copy-Konstruktor und Copy-Zuweisung mit `= delete` sperren genügt. Move-Konstruktor
  und Move-Zuweisung musst du nicht löschen: Sobald eine Klasse einen eigenen
  Destruktor oder eine eigene Copy-Operation deklariert, erzeugt der Compiler
  sie nicht (C++11). Ein `std::move` landet dann beim gelöschten Copy-Konstruktor.
  Ein explizites `= delete` für Move ist hier wirkungslos und als Gewohnheit
  schädlich: Bei kopierbaren Typen verhindert es den Rückfall auf die Kopie.
  Eine Fabrikfunktion, die die Klasse per Wert zurückgibt
  (`return DeviceHandle{fd};`), übersetzt erst ab C++17, weil dort die
  copy elision garantiert ist. In C++11/14 braucht sie einen zugänglichen
  Copy- oder Move-Konstruktor, auch wenn die Kopie wegoptimiert wird. Wie man
  den Move-Konstruktor selbst schreibt, kommt in Baustein 03.

## Bauen

`start/` in CLion öffnen (*File → Open*, das Verzeichnis `start` wählen) und mit
dem Preset `mingw-debug` bauen.
Erst lesen, dann bauen (Schritt 1).
