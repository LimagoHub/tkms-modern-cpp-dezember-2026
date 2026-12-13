# A8 Variadic Templates und Fold Expressions (Anhang)

Herkunft: `templates` und `Tag1_01Auto` aus dem Kurs 2021, überarbeitet.

## Worum es geht

Variadic Templates (C++11) erlauben Funktionen mit beliebig vielen Argumenten
beliebiger Typen, typsicher, im Gegensatz zu `printf` und `va_list`. In C++11
geht das nur über Rekursion: ein Element abarbeiten, den Rest weiterreichen,
eine Überladung für das Ende. C++17 bringt Fold Expressions, die ein ganzes
Paket in einem Ausdruck verarbeiten.

Dieses Beispiel ist kein schlecht/gut-Paar. `before` ist korrekter
C++11-Code, `after` derselbe Gedanke in C++17.

## Die Denkumstellung

Die Rekursion war ein Mittel, kein Ziel. Wer sie liest, muss die
Abbruch-Überladung suchen und den Rückgabetyp mitdenken. Der Fold sagt
direkt: "verknüpfe alle mit `+`".

## Beispiele

Pfad: [`before`](before/main.cpp), [`after`](after/main.cpp)

`before`: `log_fields` und `sum` rekursiv. Der Rückgabetyp von `sum` ist
`double`, weil `decltype(head + sum(rest...))` die eigene Überladung im
Rückgabetyp noch nicht sieht. Folge: `sum` über zwei `uint64_t` mit
2^53 + 1 ergibt 9007199254740992, eins zu wenig.

`after`: Komma-Fold für `log_fields`, `(values + ...)` für `sum` mit
abgeleitetem Rückgabetyp (`auto`, C++14). `sum` über `uint64_t` bleibt
`uint64_t` und exakt; `sum(1, 2.5)` wird `double`.

**Frage an dich:** Welchen Typ hat `sum(1, 2u)`, und was kommt bei
`sum(-1, 0u)` heraus?

## Übung

Keine. Anhang zum Nachlesen.

## Stolpersteine

- Ein unärer Fold über ein leeres Paket baut nur mit `&&`, `||` und `,`.
  Für `+` braucht es einen binären Fold mit Startwert: `(0 + ... + values)`.
- Für die Typen gelten die üblichen arithmetischen Konvertierungen. `int`
  plus `unsigned` ist `unsigned`, `sum(-1, 0u)` ist 4294967295.
- Jede Kombination von Argumenttypen erzeugt eine eigene Instanz. Bei
  Logfunktionen mit vielen Aufrufstellen wächst der Code.
- `static_assert` mit `is_arithmetic_v` (C++17) liefert eine lesbare
  Fehlermeldung. Ohne ihn kommt die Meldung aus der Tiefe des Templates.

## Diskussionspunkte

- Typsichere Logfunktion statt `printf`-Format: Der Gewinn ist, dass
  Formatfehler nicht mehr möglich sind. Der Preis ist Codegröße. Auf
  kleinen Zielen messen, bevor man sich entscheidet.
