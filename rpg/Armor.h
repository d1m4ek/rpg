#pragma once
#include <stdexcept>

// Броня — отдельный класс-атрибут. Здесь только значение и инвариант:
// сама формула урона живёт в одном месте (Unit::dealDamageTo), чтобы броня
// не вычиталась дважды.
class Armor {
    int value_;

public:
    explicit Armor(int value) : value_(value) {
        if (value < 0) throw std::invalid_argument("Armor cannot be negative");
    }

    int value() const { return value_; }
};
