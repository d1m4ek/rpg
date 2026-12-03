#pragma once
#include "Unit.h"
#include <iostream>

class IInteractionStrategy {
public:
    virtual ~IInteractionStrategy() = default;
    virtual void apply(Unit& unit) = 0;
};

// Стратегия лечения
class HealStrategy : public IInteractionStrategy {
    int amount_;
public:
    explicit HealStrategy(int amount) : amount_(amount) {}
    void apply(Unit& unit) override {
        unit.heal(amount_); // Нам понадобится метод heal в Unit
    }
};

// Стратегия нанесения урона
class DamageStrategy : public IInteractionStrategy {
    int amount_;
public:
    explicit DamageStrategy(int amount) : amount_(amount) {}
    void apply(Unit& unit) override {
        unit.takeDamage(amount_);
    }
};

// Стратегии для Алтаря (зависят от типа юнита)
class WarriorBuffStrategy : public IInteractionStrategy {
public:
    void apply(Unit& unit) override {
        // Усиливаем пехоту (в реальности тут было бы изменение атрибута, 
        // но для демо просто выведем в консоль)
        std::cout << "[Altar] Воин усилен! +5 к броне.\n";
    }
};

class ArcherBuffStrategy : public IInteractionStrategy {
public:
    void apply(Unit& unit) override {
        std::cout << "[Altar] Лучник усилен! +5 к атаке.\n";
    }
};