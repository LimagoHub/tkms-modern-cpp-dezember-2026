// Uebung 01, Aufgabe 2, Schritt 4: Stapel nach der Rule of zero.
// Das Verhalten "nach move ist die Quelle leer" steckt im Typ des Index,
// nicht mehr in Stack. Stack deklariert keine der fuenf Spezialfunktionen.
#ifndef STAPEL_HPP
#define STAPEL_HPP

#include <array>
#include <cstddef>
#include <stdexcept>
#include <utility>

class StapelException : public std::runtime_error {
public:
    explicit StapelException(const char* what) : std::runtime_error(what) {}
};

// Index, der beim move an die Quelle 0 zurueckgibt.
// Der einzige Typ, der seine Spezialfunktionen selbst schreibt.
class MoveResetIndex {
public:
    MoveResetIndex() = default;
    MoveResetIndex(const MoveResetIndex&) = default;
    auto operator=(const MoveResetIndex&) -> MoveResetIndex& = default;

    MoveResetIndex(MoveResetIndex&& other) noexcept : value_{other.value_} {
        other.value_ = 0;
    }
    auto operator=(MoveResetIndex&& other) noexcept -> MoveResetIndex& {
        const std::size_t v{other.value_};  // so auch bei Selbstzuweisung korrekt
        other.value_ = 0;
        value_ = v;
        return *this;
    }
    ~MoveResetIndex() = default;

    auto get() const noexcept -> std::size_t { return value_; }
    auto post_increment() noexcept -> std::size_t { return value_++; }
    auto pre_decrement() noexcept -> std::size_t { return --value_; }

private:
    std::size_t value_{0};
};

// index_ zeigt immer auf das naechste freie Feld:
//   index_ == 0    -> leer
//   index_ == Size -> voll
template <typename T, std::size_t Size>
class Stack {
public:
    Stack() = default;

    auto push(const T& value) -> void {
        if (full()) throw StapelException("push auf vollen Stapel");
        data_[index_.post_increment()] = value;
    }

    auto pop() -> T {
        if (empty()) throw StapelException("pop auf leeren Stapel");
        return std::move(data_[index_.pre_decrement()]);
    }

    auto empty() const -> bool { return index_.get() == 0; }
    auto full() const -> bool { return index_.get() == Size; }

private:
    std::array<T, Size> data_{};
    MoveResetIndex index_;
};

#endif
