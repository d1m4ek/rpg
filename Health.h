#pragma once
#include <stdexcept>

class Health {
    int value_;
    int max_;
public:
    explicit Health(int value) : value_(value), max_(value) {
        if (value < 0) throw std::invalid_argument("Health cannot be negative");
    }

    int value() const { return value_; }
    int max() const { return max_; }

    void decrease(int amount) {
        if (amount < 0) throw std::invalid_argument("Amount must be non-negative");
        value_ -= amount;
        if (value_ < 0) value_ = 0;
    }

    void increase(int amount) {
        if (amount < 0) throw std::invalid_argument("Amount must be non-negative");
        value_ += amount;
        if (value_ > max_) value_ = max_; // Не превышаем изначальное значение
    }

    bool isZero() const { return value_ == 0; }
};