// Uebung 01, Aufgabe 2: Stapel fester Groesse, Loesung.
#ifndef STAPEL_HPP
#define STAPEL_HPP

#include <array>
#include <cstddef>
#include <stdexcept>
#include <type_traits>
#include <utility>

class StapelException : public std::runtime_error {
public:
    explicit StapelException(const char* what) : std::runtime_error(what) {}
};

// index_ zeigt immer auf das naechste freie Feld:
//   index_ == 0    -> leer
//   index_ == Size -> voll
template <typename T, std::size_t Size>
class Stack {
public:
    Stack() : data_{}, index_{0} {}

    // 1. Destruktor: std::array raeumt seine Elemente selbst auf.
    ~Stack() = default;

    // 2. und 3. Kopie: elementweise, das kann der Compiler.
    Stack(const Stack&) = default;
    auto operator=(const Stack&) -> Stack& = default;

    // 4. Move-Konstruktor: Elemente verschieben, die Quelle ist danach leer.
    Stack(Stack&& other) noexcept(std::is_nothrow_move_constructible<T>::value)
        : data_(std::move(other.data_)), index_(other.index_) {
        other.index_ = 0;
    }

    // 5. Move-Zuweisung: wie oben, mit Schutz gegen Selbstzuweisung.
    auto operator=(Stack&& other) noexcept(std::is_nothrow_move_assignable<T>::value) -> Stack& {
        if (this != &other) {
            data_ = std::move(other.data_);
            index_ = other.index_;
            other.index_ = 0;
        }
        return *this;
    }

    // Geprueft wird vor jeder Aenderung: Ein gescheiterter Aufruf
    // laesst den Stapel unveraendert.
    auto push(const T& value) -> void {
        if (full()) throw StapelException("push auf vollen Stapel");
        data_[index_++] = value;
    }

    auto pop() -> T {
        if (empty()) throw StapelException("pop auf leeren Stapel");
        return std::move(data_[--index_]);
    }

    auto empty() const -> bool { return index_ == 0; }
    auto full() const -> bool { return index_ == Size; }

private:
    std::array<T, Size> data_;
    std::size_t index_;
};

#endif
