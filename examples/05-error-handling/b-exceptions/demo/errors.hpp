// Fachliche Exceptions der Messung. Der Typ sagt, was schiefging, und damit,
// wer wie reagieren kann. Die Hierarchie ist die einzige Vererbung im Beispiel:
// Sie erlaubt, im catch so grob oder so fein zu fangen, wie es die Stelle
// braucht.
//
//   std::runtime_error
//   └── MeasurementError          alles, was beim Messen schiefgehen kann
//       ├── SensorError           ein einzelner Sensor (Adresse) ist betroffen
//       │   └── ChecksumError     Sensor antwortet, Daten sind verfaelscht
//       └── BufferExhausted       das System hat keinen Puffer frei
#pragma once
#include <stdexcept>
#include <string>

class MeasurementError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;  // erbt die Konstruktoren (C++11)
};

// Betrifft genau einen Sensor. Die Messung koennte ohne ihn weitergehen.
class SensorError : public MeasurementError {
public:
    SensorError(int addr, const std::string& what)
        : MeasurementError(what), addr_{addr} {}
    auto address() const noexcept -> int { return addr_; }

private:
    int addr_;
};

// Der Sensor lebt, aber die Daten taugen nicht. Ein zweiter Versuch kann
// helfen, ein Austausch des Sensors ist (noch) nicht noetig.
class ChecksumError : public SensorError {
public:
    using SensorError::SensorError;
};

// Betrifft nicht einen Sensor, sondern das System: Ohne Puffer kann kein
// Sensor gelesen werden. Weitermachen ist sinnlos.
class BufferExhausted : public MeasurementError {
public:
    using MeasurementError::MeasurementError;
};
