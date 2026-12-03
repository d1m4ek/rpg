#pragma once
#include <memory>
#include <iostream>
#include <string>
#include "Strategy.h"

class NeutralObject {
protected:
    std::string name_;
    char symbol_;
    std::unique_ptr<IInteractionStrategy> strategy_;

public:
    NeutralObject(std::string name, char symbol, std::unique_ptr<IInteractionStrategy> strategy)
        : name_(std::move(name)), symbol_(symbol), strategy_(std::move(strategy)) {
    }

    virtual ~NeutralObject() = default;

    virtual void interact(Unit& unit) {
        std::cout << "[Object] " << unit.name() << " взаимодействует с " << name_ << "\n";
        strategy_->apply(unit);
    }

    char getSymbol() const { return symbol_; }
};

// 1. Сундук (дает ресурсы или бонус)
class TreasureChest : public NeutralObject {
public:
    TreasureChest() : NeutralObject("Chest", '$', std::make_unique<HealStrategy>(10)) {}
};

// 2. Ловушка (наносит урон)
class Trap : public NeutralObject {
public:
    Trap() : NeutralObject("Trap", '!', std::make_unique<DamageStrategy>(15)) {}
};

// 3. Источник (лечит)
class EnergySource : public NeutralObject {
public:
    EnergySource() : NeutralObject("Source", '+', std::make_unique<HealStrategy>(30)) {}
};

// 4. Алтарь (динамически меняет стратегию в зависимости от юнита)
class Altar : public NeutralObject {
public:
    Altar() : NeutralObject("Altar", '&', std::make_unique<WarriorBuffStrategy>()) {}

    void interact(Unit& unit) override {
        // Меняем стратегию в зависимости от типа юнита (Паттерн Стратегия в чистом виде)
        if (unit.symbol() == 'S' || unit.symbol() == 'P') { // Мечник или Копейщик
            strategy_ = std::make_unique<WarriorBuffStrategy>();
        }
        else { // Лучники/Конница
            strategy_ = std::make_unique<ArcherBuffStrategy>();
        }
        NeutralObject::interact(unit);
    }
};