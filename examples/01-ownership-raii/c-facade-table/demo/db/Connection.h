#pragma once

#include <memory>
#include "Database.h"
#include "Statement.h"

namespace db {

    // Eine Verbindung zur Datenbank. Aus ihr entstehen die Statements.
    class Connection {
    public:
        explicit Connection(std::shared_ptr<const Database> database) : database{std::move(database)} {}

        auto createStatement() -> std::unique_ptr<Statement> {
            return std::make_unique<Statement>(database);
        }

    private:
        std::shared_ptr<const Database> database;
    };

} // namespace db
