# 07-expressing-intent

## Worum es geht

Eine Indexschleife sagt, *wie* etwas passiert: Zähler anlegen, Grenze
prüfen, hochzählen, auf ein Element zugreifen. *Was* sie tut, steht
nirgends. Man muss sie lesen, um es zu erfahren, und beim Lesen prüfen, ob
Grenzen, Schrittweite und Abbruch stimmen. Dasselbe gilt für Zeiger plus
Länge: Dass beide zusammengehören, weiß nur, wer die Funktion geschrieben
hat. Der Compiler sieht zwei unabhängige Parameter.

Modernes C++ hat für die häufigen Fälle Namen und Typen:

- **Algorithmen** (`<algorithm>`, `<numeric>`) mit **Lambdas** (C++11)
  statt Indexschleifen. `count_if`, `find_if`, `remove_if`, `is_sorted`,
  `accumulate` sagen im Namen, was passiert.
- **`std::array`** (C++11) statt C-Array. Es behält seine Größe, auch als
  Parameter.
- **Sichten** statt Zeiger plus Länge: `std::string_view` (C++17) für Text,
  eine Span für alles andere. `std::span` kommt erst mit C++20. Für C++11
  bis C++17 liegt in diesem Baustein eine kleine eigene `Span<T>` bei.

Nichts davon allokiert. Algorithmen arbeiten auf jedem Bereich, der
Iteratoren hat, und ein Zeiger ist ein Iterator. Die Idiome funktionieren
deshalb auch auf den Datenstrukturen, die ihr schon habt, ohne
Standardcontainer.

## Die Denkumstellung

Die alte Frage lautet: *Wie laufe ich über die Daten?*

Die neue Frage lautet: *Was will ich über die Daten wissen?* Zählen,
finden, prüfen, entfernen, summieren. Wenn es dafür einen Algorithmus gibt,
steht sein Name im Code, und die Schleife schreibt die Standardbibliothek.

Für Parameter heißt das: Was zusammengehört, ist ein Wert. Zeiger und Länge
werden eine Sicht, und die Sicht weiß, wie lang ihre Teilbereiche sind.

## Beispiele

Jedes Beispiel ist ein eigenständiges Teilprojekt.

### a-loops-algorithms: Was die Schleife tut

Pfad: [`a-loops-algorithms/before`](a-loops-algorithms/before/main.cpp), [`a-loops-algorithms/after`](a-loops-algorithms/after/main.cpp)

Messwerte mit Aussetzern werden bereinigt und ausgewertet: eine Klasse
`SampleBlock` im C++98-Stil, ohne Heap, vier Methoden, vier Indexschleifen. Die Schleife, die Aussetzer entfernt, überspringt nach
dem Verschieben ein Element. Zwei Aussetzer hintereinander, und einer
bleibt stehen:

```text
gueltige Werte:   8 (erwartet 7)
ueber 3000:       3 (erwartet 3)
Minimum:          -32768 (erwartet 90)
erste Saettigung: Index 3 (erwartet 2)
```

In `after` steht für jede Frage ein Algorithmus: `remove_if`, `count_if`,
`min_element`, `find`. Die Bedingung ist ein Lambda. Der Bereich der
gültigen Werte ist das Iteratorpaar `first`, `last`, und jede Auswertung
läuft genau darüber.

Frage im Seminar: In welcher der vier Methoden in `before` steckt der
Fehler, und wie lange braucht ihr, um das zu sehen? Wie lange in `after`?

### b-array-span: Wo die Länge verloren geht

Pfad: [`b-array-span/before`](b-array-span/before/main.cpp), [`b-array-span/after`](b-array-span/after/main.cpp)

Ein Empfangspuffer als C-Array in einer Klasse `RxFrame`, die Arbeit machen
Hilfsfunktionen aus einer gemeinsamen Bibliothek mit Zeiger und Länge. Zwei
Fehler, beide derselben Art:

```text
nach clear: Byte 12 = 0x77 (erwartet 0x00)
Pruefsumme: falsch (erwartet gueltig)
```

`clear_buffer(uint8_t buf[FRAME_MAX])` nimmt einen Zeiger, die 32 in
der Klammer ist Dekoration, und `sizeof(buf)` ist 8. `checksum_ok`
verschiebt den Zeiger um den Kopf, zieht ihn aber nicht von der Länge ab
und summiert über das Frame hinaus.

In `after` ist der Puffer ein `std::array<std::uint8_t, 32>`, und
`clear_frame` nimmt ihn per Referenz mit Größe. `receive` liefert eine
`Span` auf den empfangenen Teil. `checksum_ok` bildet Teilbereiche mit
`subspan` und `first`, und jeder Teilbereich hat seine Länge aus dem
vorigen. `span.hpp` ist eine Teilmenge von `std::span` (C++20), in C++11
geschrieben, rund 30 Zeilen.

Frage im Seminar: Welche Funktionen in eurem Code nehmen Zeiger und Länge?
Woher weiß der Aufrufer, ob die Länge Bytes oder Elemente meint?

### c-string-view: Text zerlegen ohne Kopie

Pfad: [`c-string-view/before`](c-string-view/before/main.cpp), [`c-string-view/after`](c-string-view/after/main.cpp)

Ein Kommando liegt im Empfangspuffer, 16 Zeichen ohne Nullterminator. Die
Klasse `Command` in `before` ist C++98 ohne Heap, `std::string` fällt also
aus. Sie kopiert die Zeile in einen Member-Puffer, damit eine Null dahinter
steht, zerlegt mit `strtok` und kopiert jedes Wort in einen weiteren
Festpuffer:

```text
unbekannt: CALIBRA (erwartet CALIBRATE = 12)
Protokoll: 'SET' (erwartet 'SET CALIBRATE 12')
```

Der Parametername passt nicht in 8 Zeichen, und `strtok` hat Nullen in die
Zeile geschrieben, die danach ins Protokoll soll.

In `after` ist die Zeile ein `std::string_view` (C++17) auf den
Empfangspuffer. `next_token` liefert Teilsichten, ohne zu kopieren und ohne
den Puffer zu ändern. Vergleiche sind `==`, die Zahl liest
`std::from_chars` (C++17) und meldet, ob sie vollständig war. Ausgegeben
wird mit `%.*s` und Länge, weil `data()` nicht nullterminiert ist.

Frage im Seminar: Wie viele Festpuffer mit „das reicht schon“-Größe gibt
es in eurem Protokollcode?

## Übung

Pfad: [`exercises/07-expressing-intent`](../../exercises/07-expressing-intent/). Aufgabenstellung in
[`task.md`](../../exercises/07-expressing-intent/task.md), Startpunkt in
[`start/`](../../exercises/07-expressing-intent/start/main.cpp).

Das Ereignisprotokoll eines Geräts wird mit vier Indexschleifen
ausgewertet, ein Ergebnis ist falsch. Du ersetzt C-Array, Zeiger plus Anzahl
und Schleifen durch `std::array`, `Span` und Algorithmen und findest
dabei den Fehler.

## Stolpersteine

**`remove_if` entfernt nichts.** Es schiebt die behaltenen Elemente nach
vorn und gibt das neue Ende zurück. Was dahinter steht, ist unbestimmt
(gültig, aber mit beliebigem Wert). Wer danach bis `end()` liest, liest
Reste. Bei einem `std::vector` folgt `erase` (Erase-Remove-Idiom), bei
einem `std::array` merkt man sich das neue Ende. Siehe auch Anhang A6.

**Ein leerer Bereich liefert `last`.** `min_element`, `max_element`,
`find`, `find_if` geben bei leerem Bereich oder ohne Treffer das Ende
zurück. Vor dem Dereferenzieren vergleichen. Die `before`-Fassung von
`minimum` in Beispiel a liest bei leerem Block `s_[0]`, einen Wert, der
nicht dazugehört, und meldet nichts.

**Sichten besitzen nichts.** `string_view` und `Span` zeigen auf fremden
Speicher. Eine Sicht auf einen temporären `std::string` oder auf einen
lokalen Puffer, die die Funktion verlässt, ist dangling.
`std::string_view sv = std::string("abc");` kompiliert. Siehe 01: benutzen,
nicht besitzen.

**`string_view::data()` ist nicht nullterminiert.** Wer es an `printf("%s")`,
`atoi`, `strcmp` oder eine C-API gibt, liest über das Ende hinaus. Für
`printf` gibt es `%.*s` mit Länge, für C-APIs muss man in einen Puffer
kopieren.

**Algorithmen, die doch allokieren.** `stable_sort`, `stable_partition` und
`inplace_merge` holen sich Zusatzspeicher, wenn sie ihn bekommen. Die
Parallelfassungen (C++17, Execution Policies) können ebenfalls allokieren.
Die übrigen Algorithmen in diesem Baustein arbeiten ohne Zusatzspeicher.
`std::function` als Parameter kann beim Speichern eines Lambdas
allokieren; ein Template-Parameter für das Lambda tut es nicht.

**Rückwärts suchen.** Es gibt kein `find_last_if`. Rückwärts heißt
`find_if` über `reverse_iterator`, und `base()` zeigt ein Element hinter
den Treffer. Das ist die Stelle, an der Algorithmen umständlicher aussehen
als eine Schleife, und eine Schleife ist dort vertretbar, wenn sie richtig
ist.

**Toolchain.** `std::string_view` und `std::from_chars` (für Ganzzahlen)
brauchen C++17 und eine Bibliothek, die sie liefert: GCC ab 7 bzw. 8, MSVC
ab Visual Studio 2017 (15.7 für `from_chars`). Für Gleitkomma kam
`from_chars` in GCC erst mit 11. Ältere Toolchains im Zoo vorher prüfen.

## Diskussionspunkte

**„Eigene Schleifen sind klarer als Algorithmen.“** Für den, der sie
geschrieben hat, ja. Für den Leser ist eine Schleife eine kleine Aufgabe:
Grenzen, Abbruch, Zugriff prüfen und daraus ableiten, was gemeint war.
`count_if` mit einem Lambda namens `is_error` ist die Antwort ohne die
Aufgabe. Wo es keinen passenden Algorithmus gibt oder er sich verbiegen
muss, bleibt die Schleife, dann aber als Range-based-for (C++11) ohne
Index, wo es geht.

**„Die Standardbibliothek allokiert, das geht bei uns nicht.“** Container
wie `vector` und `string` allokieren. `std::array`, `string_view`,
Algorithmen und Lambdas nicht. Alle drei Beispiele und die Übung laufen
ohne Heap. Was allokieren kann, steht oben unter Stolpersteine.

**„Was kostet das?“** Ein Algorithmus mit Lambda wird mit Optimierung
typischerweise zur selben Schleife übersetzt, die man selbst geschrieben
hätte. Nachprüfen in Baustein 08 mit Compiler Explorer, nicht glauben.

**Die Abschlussfrage für den Baustein:** Nimm eine Funktion aus deinem
Projekt mit einer Indexschleife. Welcher Algorithmus beschreibt, was sie
tut? Wenn keiner: Woran liegt es?
