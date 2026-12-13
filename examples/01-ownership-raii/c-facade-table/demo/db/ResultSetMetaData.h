#pragma once

#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace db {

    /**
     * Beschreibt die Spalten eines Ergebnisses.
     * Die Spalten werden ab 1 gezählt. Das ist einer der Stolpersteine,
     * die die Fassade später vor dem Aufrufer versteckt.
     */
    class ResultSetMetaData {
    public:
        explicit ResultSetMetaData(std::vector<std::string> names) : names(std::move(names)) {}

        auto getColumnCount() const -> int {
            return static_cast<int>(names.size());
        }

        // column: 1 .. getColumnCount()
        auto getColumnName(int column) const -> const std::string & {
            if (column < 1 || column > getColumnCount()) {
                throw std::out_of_range("ResultSetMetaData: ungültige Spalte " + std::to_string(column));
            }
            return names[static_cast<std::size_t>(column - 1)];
        }

    private:
        std::vector<std::string> names;
    };

} // namespace db
