#pragma once
#include <map>
#include <memory>
#include <optional>
#include <string>
#include "../db/Connection.h"
#include "../db/DriverManager.h"
#include "../db/ResultSet.h"
#include "../db/ResultSetMetaData.h"
#include "../db/Statement.h"

/*
 * Die Fassade. Hinter ihr steckt ein Untersystem aus fünf Klassen
 * (DriverManager, Connection, Statement, ResultSet, ResultSetMetaData),
 * die man in der richtigen Reihenfolge verbinden muss, deren Spalten ab 1
 * gezählt werden und die man alle wieder freigeben muss.
 *
 * Table bietet dafür eine schmale Schnittstelle:
 *   Table table{"select ..."};
 *   while (table.next()) { ... table.getString(i) ... }
 * Der Aufrufer kennt kein Connection, kein Statement und kein ResultSet.
 *
 * ---------------------------------------------------------------------------
 * Worum es in Baustein 01 geht: besitzende und nicht besitzende Zeiger
 * ---------------------------------------------------------------------------
 *
 * Table mischt zwei Arten, auf ein Objekt zu zeigen, und zwar mit Absicht:
 *
 * 1. BESITZEN: std::unique_ptr als Member (connection, statement, resultSet).
 *    Table ist der einzige Besitzer. Wenn Table stirbt, sterben die drei
 *    Objekte mit, ohne dass irgendwo delete steht. Es gibt genau eine Stelle,
 *    die für die Freigabe zuständig ist, und die steht im Typ.
 *
 * 2. BENUTZEN: Die privaten get-Funktionen liefern db::Connection&,
 *    db::Statement& usw. Das ist ein nicht besitzender Zugriff, gleichwertig
 *    zu einem rohen Zeiger, der nie null ist. Wer so eine Referenz bekommt,
 *    darf das Objekt benutzen, aber nicht freigeben und nicht länger behalten,
 *    als Table lebt.
 *
 * Die Regel dahinter: Ein unique_ptr steht dort, wo Lebensdauer entschieden
 * wird. Überall sonst reicht eine Referenz (oder ein roher Zeiger, wenn
 * "kein Objekt" ein gültiger Wert ist). Ein roher Zeiger ist also nicht
 * verboten, er bedeutet nur: "Ich besitze das nicht."
 * Falsch wäre es, aus einer solchen Referenz einen zweiten Besitzer zu machen,
 * etwa std::unique_ptr<db::Statement>(&getStatement()). Dann gäbe es zwei
 * Besitzer und eine doppelte Freigabe.
 *
 * Wer besitzt was im Untersystem?
 *   - DriverManager::getConnection, Connection::createStatement und
 *     Statement::executeQuery liefern std::unique_ptr. Die Signatur sagt:
 *     "Das Ergebnis gehört ab jetzt dir." In C stünde dort ein roher Zeiger
 *     und im Handbuch "muss mit xyz_free() freigegeben werden".
 *   - ResultSetMetaData kommt als Wert zurück und liegt in einem std::optional.
 *     Kein Heap, kein Zeiger: Wertsemantik (Baustein 02). optional heißt hier
 *     nur "noch nicht angelegt" (lazy).
 *   - Die Daten selbst (db::Database) teilen sich Connection, Statement und
 *     ResultSet über std::shared_ptr<const Database>. Das ist echter geteilter
 *     Besitz: Wer zuletzt geht, gibt frei.
 *
 * Lazy Initialization: Jede get-Funktion legt ihr Objekt beim ersten Aufruf an
 * und davor alles, wovon es abhängt. Der Zeiger ist dabei gleichzeitig das
 * Flag "schon angelegt?". Ein leerer unique_ptr ist ein gültiger Zustand.
 */
namespace facade {
    class Table {
    public:
        explicit Table(const std::string &sql) : sql_{sql} {}

        // Kein eigener Destruktor nötig (Rule of Zero): Die Member räumen sich
        // selbst auf. Kopieren ist automatisch verboten, weil unique_ptr nicht
        // kopierbar ist. Das ist richtig so: Zwei Tables mit derselben
        // Connection wären zwei Besitzer.

        // Spalten werden hier ab 0 gezählt, wie in C++ üblich (das Untersystem zählt ab 1).
        auto getColumnName(int i) -> const std::string & {
            // Auch hier eine Referenz ohne Besitz: Der String gehört dem
            // ResultSetMetaData im optional. Sie bleibt gültig, solange Table lebt.
            return getResultSetMetaData().getColumnName(i + 1);
        }

        auto getString(int column) -> std::string {
            return getString(getColumnName(column));
        }

        auto getString(const std::string &name) -> std::string {
            // Rückgabe per Wert: Der Aufrufer bekommt eine eigene Kopie und
            // muss sich um keine Lebensdauer kümmern.
            return zeile.at(name);
        }

        auto getColumnCount() -> int {
            if (columnCount == -1) {
                columnCount = getResultSetMetaData().getColumnCount();
            }
            return columnCount;
        }

        // Geht zur nächsten Zeile und legt ihre Werte ab. false, wenn keine mehr da ist.
        auto next() -> bool {
            if (!getResultSet().next()) {
                return false;
            }
            exchangeData();
            return true;
        }

    private:
        // Kopiert die aktuelle Zeile aus dem ResultSet in die Map (Spaltenname -> Wert),
        // damit der Wert einer Spalte mehrfach gelesen werden kann.
        auto exchangeData() -> void {
            for (int column = 0; column < getColumnCount(); ++column) {
                zeile[getColumnName(column)] = getResultSet().getString(getColumnName(column));
            }
        }

        // Die get-Funktionen geben Referenzen heraus: benutzen ja, besitzen nein.
        auto getConnection() -> db::Connection & {
            if (!connection) {
                // Der unique_ptr aus dem Untersystem wird hierher verschoben
                // (Move-Zuweisung, Baustein 03). Ab jetzt besitzt Table die Verbindung.
                connection = db::DriverManager::getConnection(CONNECTION_STRING, "sa", "");
            }
            return *connection;
        }

        auto getStatement() -> db::Statement & {
            if (!statement) {
                statement = getConnection().createStatement();
            }
            return *statement;
        }

        auto getResultSet() -> db::ResultSet & {
            if (!resultSet) {
                resultSet = getStatement().executeQuery(sql_);
            }
            return *resultSet;
        }

        auto getResultSetMetaData() -> const db::ResultSetMetaData & {
            if (!resultSetMetaData) {
                resultSetMetaData = getResultSet().getMetaData();
            }
            return *resultSetMetaData;
        }

        static constexpr const char *CONNECTION_STRING = "db:c:/tmp/db/tkms";

        // Hinweis: Ein const-Member verhindert die Move-Zuweisung von Table.
        // Für dieses Beispiel egal, als Muster aber nicht zu empfehlen.
        const std::string sql_;

        // Reihenfolge wichtig: Member werden in umgekehrter Reihenfolge ihrer
        // Deklaration zerstört. Zuerst die Zeile und die Metadaten, dann das
        // ResultSet, dann das Statement, zuletzt die Verbindung. In einer echten
        // Datenbank-API (ODBC, JDBC-artige C++-Bibliotheken) hängt ein ResultSet
        // an seinem Statement und das Statement an seiner Verbindung. Die
        // umgekehrte Reihenfolge wäre dort ein Zugriff auf schon freigegebene
        // Objekte. In dieser Simulation hält ein shared_ptr die Daten am Leben,
        // deshalb würde es hier nicht auffallen.
        std::unique_ptr<db::Connection> connection;
        std::unique_ptr<db::Statement> statement;
        std::unique_ptr<db::ResultSet> resultSet;
        std::optional<db::ResultSetMetaData> resultSetMetaData;
        std::map<std::string, std::string> zeile;
        int columnCount{-1};
    };
} // namespace facade
