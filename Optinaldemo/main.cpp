// A10 a-return: Eine Funktion gibt std::optional<T> zurueck (C++17, <optional>).
// Ein optional enthaelt entweder einen Wert oder nichts. Der Aufrufer sieht
// am Typ, dass "nichts" moeglich ist, und muss damit umgehen.
#include <cstdio>
#include <optional>

// Liest die Temperatur eines Sensors in Grad Celsius.
// Sensor 2 ist nicht angeschlossen, Sensoren ab 4 gibt es nicht.
auto read_temperature(int sensor) -> std::optional<int> {
    if (sensor < 0 || sensor > 3) return std::nullopt;  // leer: Sensor gibt es nicht
    if (sensor == 2) return {};                          // leer: {} heisst dasselbe
    return 20 + sensor;                                  // gefuellt: der Wert selbst
}

auto main() -> int {
    // 1. Pruefen mit if, dann zugreifen mit *
    for (int sensor = 0; sensor < 5; ++sensor) {
        const std::optional<int> temp = read_temperature(sensor);
        if (temp)
            std::printf("Sensor %d: %d Grad\n", sensor, *temp);
        else
            std::printf("Sensor %d: kein Wert\n", sensor);
    }

    // 2. Dasselbe mit has_value(), fuer alle, die es ausgeschrieben moegen
    const auto t1 = read_temperature(1);
    std::printf("Sensor 1 hat einen Wert: %s\n", t1.has_value() ? "ja" : "nein");

    // 3. Ersatzwert, wenn das optional leer ist
    std::printf("Sensor 2 oder -273: %d\n", read_temperature(2).value_or(-273));
    std::printf("Sensor 3 oder -273: %d\n", read_temperature(3).value_or(-273));

    // 4. if mit Initialisierung (C++17): temp lebt nur im if/else
    if (const auto temp = read_temperature(9))
        std::printf("Sensor 9: %d Grad\n", *temp);
    else
        std::printf("Sensor 9: gibt es nicht\n");

    return 0;
}
