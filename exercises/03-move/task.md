# Übung 03: Ein Geräte-Handle verschiebbar machen

**Ausgangslage.** `device.hpp` simuliert eine Geräteschicht wie eine C-API:
`dev::open` liefert einen Deskriptor, `dev::close` gibt ihn frei. Die Schicht
zählt offene Deskriptoren und meldet jedes `close` auf einen Deskriptor, der
nicht offen ist.

`DeviceHandle` in `start/main.cpp` ist im C++98-Stil geschrieben: Der
Kopierkonstruktor ist privat und nicht implementiert, damit niemand den
Deskriptor zweimal schließt. Deshalb kann das Handle weder zurückgegeben
noch in einen `std::vector` gestellt werden. Es wird mit `new` angelegt und
als Zeiger herumgereicht. Der `Bus` übernimmt die Handles und gibt sie frei.
Das steht im Kommentar.

Die Ausgabe endet mit:

```text
offene Deskriptoren: 1, Fehlbedienungen: 0
```

**Aufgabe, in vier Schritten:**

1. Finde durch Lesen, welcher Deskriptor offen bleibt und warum. Erst danach
   bauen und laufen lassen.
2. Mach `DeviceHandle` verschiebbar: Move-Konstruktor und Move-Zuweisung,
   beide `noexcept`. Kopieren bleibt verboten, jetzt mit `= delete` (C++11).
   Ein verschobenes Handle darf im Destruktor nichts schließen.
3. Stell das Programm auf Werte um: `open_checked` gibt ein `DeviceHandle`
   zurück, `Bus` hält ein `std::vector<DeviceHandle>`, `attach` nimmt das
   Handle per Wert. Kein `new`, kein `delete`, kein Destruktor in `Bus`.
4. Das Ersatzgerät `spare` wird ein Wert. Die Zuweisung von `adc3` muss
   `adc2` schließen.

Richtig ist, wenn die Ausgabe endet mit:

```text
offene Deskriptoren: 0, Fehlbedienungen: 0
```

**Zusatz für Schnelle:**

- Sichere die Eigenschaften mit `static_assert` ab: nicht kopierbar, Move
  `noexcept`. Die Traits stehen in `<type_traits>` (C++11).
- Nimm `noexcept` wieder weg. Kopiert der `vector` jetzt beim Wachsen?
  Begründe es, bevor du es ausprobierst.
- Geht es auch ohne eigene Move-Operationen, nur mit `std::unique_ptr` und
  einem Deleter? Was steht im Weg, wenn der Deskriptor ein `int` ist?

## Bauen

`start/` in CLion öffnen (*File → Open*, das Verzeichnis `start` wählen) und mit
dem Preset `mingw-debug` bauen. Erst lesen, dann bauen (Schritt 1).
