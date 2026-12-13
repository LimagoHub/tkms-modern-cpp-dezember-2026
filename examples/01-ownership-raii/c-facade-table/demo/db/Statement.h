#pragma once

#include <algorithm>
#include <cctype>
#include <memory>
#include <stdexcept>
#include <string>
#include "Database.h"
#include "ResultSet.h"

namespace db {

    /**
     * Führt einen SQL-Text aus. Diese Simulation versteht nur
     * "select * from tbl_personen".
     */
    class Statement {
    public:
        explicit Statement(std::shared_ptr<const Database> database) : database{std::move(database)} {}

        auto executeQuery(const std::string &sql) -> std::unique_ptr<ResultSet> {
            std::string normalized = sql;
            std::transform(normalized.begin(), normalized.end(), normalized.begin(),
                           [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            if (normalized != "select * from tbl_personen") {
                throw std::invalid_argument("Statement: nicht unterstützte Abfrage: " + sql);
            }
            return std::make_unique<ResultSet>(database);
        }

    private:
        std::shared_ptr<const Database> database;
    };

} // namespace db
