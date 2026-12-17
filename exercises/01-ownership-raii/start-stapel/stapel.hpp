// Uebung 01, Aufgabe 2: Stapel fester Groesse.
// Diese Datei ist dein Arbeitsplatz. Die Methoden sind nur Platzhalter,
// damit das Projekt von Anfang an baut. main.cpp bleibt unveraendert.
#ifndef STAPEL_HPP
#define STAPEL_HPP

#include <array>
#include <cstddef>
#include <stdexcept>

// TODO: StapelException von std::runtime_error ableiten.
class StapelException {
};

template <typename T, std::size_t Size>
class Stack {
public:
    Stack() {}

    // TODO: Destruktor, Copy-Konstruktor, Copy-Zuweisung,
    //       Move-Konstruktor, Move-Zuweisung (Rule of five).

    void push(const T& /*value*/) {
        // TODO
    }

    T pop() {
        // TODO
        return T();
    }

    bool empty() const {
        // TODO
        return true;
    }

    bool full() const {
        // TODO
        return false;
    }

private:
    // TODO: std::array als Speicher und ein Index auf das naechste freie Feld.
};

#endif
