// demo: Besitzende und nicht besitzende Zeiger in einer Fassade.
// Die Erläuterungen stehen als Kommentar in facade/Table.h.
//
// Das Untersystem (Namespace db) ist eine kleine Datenbank-Schnittstelle: Um eine Tabelle
// zu lesen, braucht man DriverManager, Connection, Statement, ResultSet und
// ResultSetMetaData. Vorlage: Kurs Design Patterns, Tag 3, Facade.

#include <iomanip>
#include <iostream>
#include "db/Connection.h"
#include "db/DriverManager.h"
#include "db/ResultSet.h"
#include "db/ResultSetMetaData.h"
#include "db/Statement.h"
#include "facade/Table.h"

namespace {
    constexpr int SPALTENBREITE = 40;
}

// Ohne Fassade: Der Aufrufer bedient das Untersystem selbst. Die drei
// unique_ptr sind lokale Besitzer, aufgeräumt wird am Ende der Funktion
// rückwärts: ResultSet, Statement, Connection.
auto ohneFassade() -> void {
    auto connection = db::DriverManager::getConnection("db:c:/tmp/db/tkms", "sa", "");
    auto statement = connection->createStatement();
    auto resultSet = statement->executeQuery("select * from tbl_personen");
    const db::ResultSetMetaData metaData = resultSet->getMetaData();

    // Spalten zählen ab 1!
    for (int i = 1; i <= metaData.getColumnCount(); ++i) {
        std::cout << std::left << std::setw(SPALTENBREITE) << metaData.getColumnName(i);
    }
    std::cout << "\n";
    while (resultSet->next()) {
        for (int i = 1; i <= metaData.getColumnCount(); ++i) {
            std::cout << std::left << std::setw(SPALTENBREITE) << resultSet->getString(metaData.getColumnName(i));
        }
        std::cout << "\n";
    }
}

// Mit Fassade: dieselbe Ausgabe, ein Objekt, keine Reihenfolge, keine Verwaltung.
auto mitFassade() -> void {
    facade::Table table{"select * from tbl_personen"};

    for (int i = 0; i < table.getColumnCount(); ++i) {
        std::cout << std::left << std::setw(SPALTENBREITE) << table.getColumnName(i);
    }
    std::cout << "\n";
    while (table.next()) {
        for (int i = 0; i < table.getColumnCount(); ++i) {
            std::cout << std::left << std::setw(SPALTENBREITE) << table.getString(i);
        }
        std::cout << "\n";
    }
}

auto main() -> int {
    std::cout << "--- Ohne Fassade ---\n";
    ohneFassade();

    std::cout << "\n--- Mit Fassade ---\n";
    mitFassade();

    std::cout << "\n--- Alle Zeilen zählen und eine Zelle über den Namen lesen ---\n";
    facade::Table table{"select * from tbl_personen"};
    int anzahl = 0;
    std::string letzterNachname;
    while (table.next()) {
        ++anzahl;
        letzterNachname = table.getString("last_name");
    }
    std::cout << anzahl << " Zeilen, letzter Nachname: " << letzterNachname << "\n";

    // Fehler im Untersystem erreichen den Aufrufer als Ausnahme. Was bis dahin
    // angelegt war (Connection, Statement), räumen die unique_ptr in Table auf.
    std::cout << "\n--- Fehlerfall ---\n";
    try {
        facade::Table kaputt{"select * from gibt_es_nicht"};
        kaputt.next();
    } catch (const std::exception &e) {
        std::cout << "Fehler: " << e.what() << "\n";
    }
    return 0;
}
