# Übung 10: Von C++14 nach C++17

**Ausgangslage.** `start/main.cpp` ist ein Telemetrie-Protokoll im
C++14-Stil. Es übersetzt auch mit `-std=c++14` und gibt aus:

```text
Telegramm 0: Art 1, 5 Bytes Nutzdaten
Telegramm 1: Art 3, 4 Bytes Nutzdaten
Telegramm 2: ungueltig
Telegramm 3: Art 3, 4 Bytes Nutzdaten
Telegramm 4: ungueltig
haeufigste Art: 3 (2 mal)
Antwort: A5 03 FE D4
```

**Aufgabe.** Bring den Code auf C++17. Die Ausgabe bleibt Zeichen für
Zeichen gleich. In dieser Reihenfolge:

1. `parse_header` gibt `std::optional<Header>` zurück statt `bool` mit
   Ausgabeparameter. Die Schleife in `main` prüft mit `if (const auto h =
   ...)`.
2. Die drei `put_be`-Funktionen werden eine, mit `if constexpr`.
3. `most_frequent` liefert eine kleine Struktur statt `std::pair`, und
   `main` liest sie mit structured bindings.
4. Die Kleinigkeiten: verschachtelter Namespace, `inline constexpr` statt
   `static const`, `[[fallthrough]]`, CTAD bei `lock_guard`, `[[nodiscard]]`
   wo es passt.

Nach jedem Schritt bauen und die Ausgabe vergleichen.

**Zusatz für Schnelle:**

- Setze `[[nodiscard]]` an `parse_header`. Gibt es eine Stelle, an der der
  Compiler jetzt warnt?
- Ruf `put_be` mit `1.5` auf, einmal in `start`, einmal in deiner Fassung.
  Was passiert jeweils?
- Welche deiner Änderungen gehen auch mit `-std=c++14` noch durch?

## Bauen

`start/` in CLion öffnen (*File → Open*, das Verzeichnis `start` wählen) und
mit dem Preset `mingw-debug` bauen.
