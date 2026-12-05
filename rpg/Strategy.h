#pragma once
#include <iostream>
#include <memory>

#include "Unit.h"

// Стратегия взаимодействия нейтрального объекта с юнитом.
// apply меняет наблюдаемое состояние юнита и возвращает true, если эффект
// действительно применён (например, лечение на полном HP — false).
class IInteractionStrategy {
public:
    virtual ~IInteractionStrategy() = default;

    virtual const char* name() const = 0;
    virtual bool apply(Unit& unit) = 0;
    virtual std::unique_ptr<IInteractionStrategy> clone() const = 0;
};

// Сундук: начисляет ресурсы. Ресурсы копятся у юнита и уходят в базу
// через событие ResourceGained — это отдельная семантика от лечения.
class ResourceStrategy : public IInteractionStrategy {
    int amount_;
public:
    explicit ResourceStrategy(int amount) : amount_(amount) {}

    const char* name() const override { return "Resource"; }

    bool apply(Unit& unit) override {
        if (amount_ <= 0 || !unit.isAlive()) return false;
        unit.gainResources(amount_);
        std::cout << "[Chest] " << unit.name() << " получил " << amount_ << " ресурсов\n";
        return true;
    }

    std::unique_ptr<IInteractionStrategy> clone() const override {
        return std::make_unique<ResourceStrategy>(*this);
    }
};

// Источник: восстанавливает здоровье, но не выше максимума.
class HealStrategy : public IInteractionStrategy {
    int amount_;
public:
    explicit HealStrategy(int amount) : amount_(amount) {}

    const char* name() const override { return "Heal"; }

    bool apply(Unit& unit) override {
        const int healed = unit.heal(amount_);
        if (healed <= 0) {
            std::cout << "[Source] " << unit.name() << " уже имеет полное здоровье\n";
            return false;
        }
        std::cout << "[Source] " << unit.name() << " восстановил " << healed
                  << " HP (текущее: " << unit.healthValue() << "/" << unit.maxHealth() << ")\n";
        return true;
    }

    std::unique_ptr<IInteractionStrategy> clone() const override {
        return std::make_unique<HealStrategy>(*this);
    }
};

// Ловушка: наносит фиксированный урон.
class DamageStrategy : public IInteractionStrategy {
    int amount_;
public:
    explicit DamageStrategy(int amount) : amount_(amount) {}

    const char* name() const override { return "Damage"; }

    bool apply(Unit& unit) override {
        if (!unit.isAlive()) return false;
        const bool died = unit.takeDamage(amount_);
        std::cout << "[Trap] " << unit.name() << " получил " << amount_
                  << " урона (HP: " << unit.healthValue() << "/" << unit.maxHealth() << ")"
                  << (died ? " — погиб" : "") << "\n";
        return true;
    }

    std::unique_ptr<IInteractionStrategy> clone() const override {
        return std::make_unique<DamageStrategy>(*this);
    }
};

// Алтарь усиливает разные категории по-разному: усиление меняет атрибуты
// на 3 хода и затухает в Unit::tickBuffs (advanceTurn).
class WarriorBuffStrategy : public IInteractionStrategy {
public:
    const char* name() const override { return "WarriorBuff"; }

    bool apply(Unit& unit) override {
        unit.addBuff(0, 5, 3);
        std::cout << "[Altar] " << unit.name() << " (Infantry): +5 к броне на 3 хода\n";
        return true;
    }

    std::unique_ptr<IInteractionStrategy> clone() const override {
        return std::make_unique<WarriorBuffStrategy>(*this);
    }
};

class ArcherBuffStrategy : public IInteractionStrategy {
public:
    const char* name() const override { return "ArcherBuff"; }

    bool apply(Unit& unit) override {
        unit.addBuff(5, 0, 3);
        std::cout << "[Altar] " << unit.name() << " (Archer): +5 к атаке на 3 хода\n";
        return true;
    }

    std::unique_ptr<IInteractionStrategy> clone() const override {
        return std::make_unique<ArcherBuffStrategy>(*this);
    }
};

class CavalryBuffStrategy : public IInteractionStrategy {
public:
    const char* name() const override { return "CavalryBuff"; }

    bool apply(Unit& unit) override {
        unit.addBuff(3, 2, 3);
        std::cout << "[Altar] " << unit.name() << " (Cavalry): +3 к атаке, +2 к броне на 3 хода\n";
        return true;
    }

    std::unique_ptr<IInteractionStrategy> clone() const override {
        return std::make_unique<CavalryBuffStrategy>(*this);
    }
};
