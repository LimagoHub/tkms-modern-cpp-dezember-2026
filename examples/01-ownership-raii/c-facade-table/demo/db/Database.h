#pragma once

#include <memory>
#include <sstream>
#include <string>
#include <vector>

namespace db {

    /**
     * Ersatz für eine echte Datenbank: eine Tabelle, die aus einem eingebetteten
     * Text gelesen wird (Trennzeichen ";", erste Zeile = Spaltennamen).
     * Sie gehört nicht zum Thema. Sie macht das Beispiel lauffähig, ohne eine
     * Datenbankbibliothek oder eine Datei zu brauchen.
     */
    class Database {
    public:
        using Row = std::vector<std::string>;

        static auto load() -> std::shared_ptr<const Database> {
            static const char *const text =
                "id;first_name;last_name\n"
                "aebbf9c5-267b-423d-8b27-906c6ebb966e;Raynard;Renard\n"
                "5950ebe3-5aaa-4429-b271-9ccb842e52ca;Sandy;Redwall\n"
                "e52e2d74-8f74-49b5-8027-42c68acd03cc;Aharon;Adam\n"
                "b098cd16-8e2c-40b1-84ed-45e8cfa8f405;Chicky;Haskew\n"
                "1c6e7b9f-097b-4d6a-a736-75b65054efaf;Modestia;Pritty\n";
            auto database = std::shared_ptr<Database>{new Database()};
            std::istringstream in{text};
            std::string line;
            bool header = true;
            while (std::getline(in, line)) {
                if (line.empty()) continue;
                Row cells = split(line);
                if (header) {
                    database->columns = std::move(cells);
                    header = false;
                } else {
                    database->rows.push_back(std::move(cells));
                }
            }
            return database;
        }

        auto getColumns() const -> const Row & { return columns; }
        auto getRows() const -> const std::vector<Row> & { return rows; }

    private:
        Database() = default;

        static auto split(const std::string &line) -> Row {
            Row cells;
            std::istringstream stream{line};
            std::string cell;
            while (std::getline(stream, cell, ';')) {
                cells.push_back(cell);
            }
            return cells;
        }

        Row columns;
        std::vector<Row> rows;
    };

} // namespace db
