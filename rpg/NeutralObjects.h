#pragma once
#include <iostream>
#include <memory>
#include <string>

#include "Strategy.h"

// Базовый нейтральный объект. Держит стратегию и реализует общий сценарий
// взаимодействия; одноразовость документируется флагом oneShot (повторное
// взаимодействие не применяет эффект повторно).
class NeutralObject {
protected:
    std::string name_;
    char symbol_;
    std::unique_ptr<IInteractionStrategy> strategy_;
    bool oneShot_;
    bool used_ = false;

    NeutralObject(std::string name, char symbol,
                  std::unique_ptr<IInteractionStrategy> strategy, bool oneShot)
        : name_(std::move(name)), symbol_(symbol),
          strategy_(std::move(strategy)), oneShot_(oneShot) {
    }

    // Копия состояния для глубокого копирования поля: стратегия клонируется,
    // чтобы копия мира не делила её с оригиналом.
    NeutralObject(const NeutralObject& other)
        : name_(other.name_), symbol_(other.symbol_),
          strategy_(other.strategy_ ? other.strategy_->clone() : nullptr),
          oneShot_(other.oneShot_), used_(other.used_) {
    }

public:
    virtual ~NeutralObject() = default;

    virtual std::shared_ptr<NeutralObject> clone() const = 0;

    virtual bool interact(Unit& unit) {
        if (used_) {
            std::cout << "[Object] " << name_ << " уже пуст/использован\n";
            return false;
        }
        if (!unit.isAlive()) return false;

        const bool applied = strategy_ && strategy_->apply(unit);
        if (applied && oneShot_) used_ = true;
        return applied;
    }

    char getSymbol() const { return symbol_; }
    const std::string& name() const { return name_; }
    bool isUsed() const { return used_; }
    const IInteractionStrategy* strategy() const { return strategy_.get(); }
};

// Сундук: ресурсы, одноразовый.
class TreasureChest : public NeutralObject {
public:
    TreasureChest() : NeutralObject("TreasureChest", '$', std::make_unique<ResourceStrategy>(150), true) {}

    std::shared_ptr<NeutralObject> clone() const override {
        return std::make_shared<TreasureChest>(*this);
    }
};

// Ловушка: урон, одноразовая.
class Trap : public NeutralObject {
public:
    Trap() : NeutralObject("Trap", '!', std::make_unique<DamageStrategy>(30), true) {}

    std::shared_ptr<NeutralObject> clone() const override {
        return std::make_shared<Trap>(*this);
    }
};

// Источник: лечение, многоразовый, но ограничен максимумом здоровья.
class EnergySource : public NeutralObject {
public:
    EnergySource() : NeutralObject("EnergySource", '+', std::make_unique<HealStrategy>(25), false) {}

    std::shared_ptr<NeutralObject> clone() const override {
        return std::make_shared<EnergySource>(*this);
    }
};

// Алтарь: усиление, стратегия выбирается по категории юнита (а не по символу).
class Altar : public NeutralObject {
public:
    Altar() : NeutralObject("Altar", '&', std::make_unique<WarriorBuffStrategy>(), false) {}

    bool interact(Unit& unit) override {
        switch (unit.category()) {
        case UnitCategory::Infantry:
            strategy_ = std::make_unique<WarriorBuffStrategy>();
            break;
        case UnitCategory::Archer:
            strategy_ = std::make_unique<ArcherBuffStrategy>();
            break;
        case UnitCategory::Cavalry:
            strategy_ = std::make_unique<CavalryBuffStrategy>();
            break;
        }
        return NeutralObject::interact(unit);
    }

    std::shared_ptr<NeutralObject> clone() const override {
        return std::make_shared<Altar>(*this);
    }
};

// Единое представление нейтрального объекта для журнала.
inline std::ostream& operator<<(std::ostream& os, const NeutralObject& object) {
    os << object.name() << " [" << object.getSymbol() << "]";
    if (object.isUsed()) os << " (used)";
    return os;
}
