#pragma once
#include <algorithm>
#include <stdexcept>

// Здоровье: значение всегда в диапазоне [0, max], лечение не превышает максимум.
class Health {
    int value_;
    int max_;

public:
    explicit Health(int maxHealth) : value_(maxHealth), max_(maxHealth) {
        if (maxHealth < 0) throw std::invalid_argument("Health max cannot be negative");
    }

    int value() const { return value_; }
    int max() const { return max_; }
    bool isZero() const { return value_ == 0; }
    bool isFull() const { return value_ >= max_; }

    // Возвращает фактически снятые единицы здоровья.
    int decrease(int amount) {
        if (amount < 0) throw std::invalid_argument("Damage cannot be negative");
        const int before = value_;
        value_ = (std::max)(0, value_ - amount);
        return before - value_;
    }

    // Возвращает фактически восстановленные единицы (с учётом предела max).
    int increase(int amount) {
        if (amount < 0) throw std::invalid_argument("Heal amount cannot be negative");
        const int before = value_;
        value_ = (std::min)(max_, value_ + amount);
        return value_ - before;
    }
};
