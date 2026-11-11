#pragma once
#include <stdexcept>

class Armor {
    int value_;
public:
    explicit Armor(int value) : value_(value) {
        if (value < 0) throw std::invalid_argument("Armor cannot be negative");
    }

    int value() const { return value_; }

    // Возвращает урон, который пройдёт после уменьшения бронёй
    int reduceDamage(int damage) const {
        if (damage < 0) throw std::invalid_argument("Damage must be non-negative");
        int reduced = damage - value_;
        return reduced > 0 ? reduced : 0;
    }
};