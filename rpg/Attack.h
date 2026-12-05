#pragma once
#include <stdexcept>

// Атака — отдельный класс-атрибут. Формула урона одна и находится
// в Unit::dealDamageTo, чтобы не дублировать вычитание брони.
class Attack {
    int value_;

public:
    explicit Attack(int value) : value_(value) {
        if (value < 0) throw std::invalid_argument("Attack cannot be negative");
    }

    int value() const { return value_; }
};
