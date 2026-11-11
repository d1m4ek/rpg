#pragma once
#include "Armor.h"
#include <stdexcept>

class Attack {
    int value_;
public:
    explicit Attack(int value) : value_(value) {
        if (value < 0) throw std::invalid_argument("Attack cannot be negative");
    }

    int value() const { return value_; }

    int calculateDamage(const Armor& targetArmor) const {
        return targetArmor.reduceDamage(value_);
    }
};