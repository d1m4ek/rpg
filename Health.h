#pragma once
#include <stdexcept>

class Health {
    int value_;
public:
    explicit Health(int value) : value_(value) {
        if (value < 0) throw std::invalid_argument("Health cannot be negative");
    }

    int value() const { return value_; }

    void decrease(int amount) {
        if (amount < 0) throw std::invalid_argument("Amount must be non-negative");
        value_ -= amount;
        if (value_ < 0) value_ = 0;   // инвариант: не уходим в минус
    }

    void increase(int amount) {
        if (amount < 0) throw std::invalid_argument("Amount must be non-negative");
        value_ += amount;
    }

    bool isZero() const { return value_ == 0; }
};