#pragma once

#include <memory>
#include <stdexcept>
#include <string>
#include "Connection.h"
#include "Database.h"

namespace db {

    /**
     * Einstiegspunkt des Untersystems: Hier holt man sich die Verbindung. Die Simulation ignoriert die URL und prüft
     * nur den Benutzer. Die Daten kommen immer aus der eingebetteten Tabelle.
     */
    class DriverManager {
    public:
        static auto getConnection(const std::string &url, const std::string &user, const std::string &password)
                -> std::unique_ptr<Connection> {
            (void) url;
            (void) password;
            if (user != "sa") {
                throw std::runtime_error("DriverManager: Anmeldung fehlgeschlagen für " + user);
            }
            return std::make_unique<Connection>(Database::load());
        }
    };

} // namespace db
