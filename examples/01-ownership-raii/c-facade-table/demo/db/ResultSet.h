#pragma once

#include <algorithm>
#include <memory>
#include <stdexcept>
#include <string>
#include "Database.h"
#include "ResultSetMetaData.h"

namespace db {

    /**
     * Das Ergebnis einer Abfrage, Zeile für Zeile.
     * Der Cursor steht am Anfang VOR der ersten Zeile: Erst next() holt die erste.
     * Werte liest man über den Spaltennamen.
     */
    class ResultSet {
    public:
        explicit ResultSet(std::shared_ptr<const Database> database) : database{std::move(database)} {}

        auto next() -> bool {
            // Hinter der letzten Zeile bleibt der Cursor stehen, next() liefert dann immer false.
            if (position <= database->getRows().size()) {
                ++position;
            }
            return position <= database->getRows().size();
        }

        auto getString(const std::string &columnName) const -> std::string {
            if (position == 0 || position > database->getRows().size()) {
                throw std::logic_error("ResultSet: keine aktuelle Zeile (next() aufrufen)");
            }
            const auto &columns = database->getColumns();
            const auto it = std::find(columns.begin(), columns.end(), columnName);
            if (it == columns.end()) {
                throw std::invalid_argument("ResultSet: unbekannte Spalte " + columnName);
            }
            return database->getRows()[position - 1][static_cast<std::size_t>(it - columns.begin())];
        }

        auto getMetaData() const -> ResultSetMetaData {
            return ResultSetMetaData{database->getColumns()};
        }

    private:
        std::shared_ptr<const Database> database;
        std::size_t position{0};   // 0 = vor der ersten Zeile
    };

} // namespace db
