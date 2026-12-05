#include "Base.h"

#include <iostream>
#include <string>

Base::Base(GameField& field, int health, int maxUnits, int defenseLevel, int resources)
    : health_(health), maxUnits_(maxUnits), defenseLevel_(defenseLevel),
      resources_(resources), field_(field) {
}

Base::~Base() {
    // Отписываемся от тех юнитов, которые ещё живы. Учёт ведётся по ID,
    // поэтому после гибели/удаления юнита висячих подписок не остаётся.
    for (const auto& entry : units_) {
        if (Unit* unit = field_.findById(entry.first)) {
            unit->unsubscribe(this);
        }
    }
}

bool Base::createUnit(const UnitFactory& factory, bool isLight, Position pos) {
    if (currentUnits() >= maxUnits_) {
        std::cout << "[Base] Отказ: лимит юнитов исчерпан (" << currentUnits()
                  << "/" << maxUnits_ << ")\n";
        return false;
    }

    std::unique_ptr<Unit> unit = isLight ? factory.createLight(pos) : factory.createHeavy(pos);
    if (!unit) {
        std::cout << "[Base] Отказ: фабрика не создала юнита\n";
        return false;
    }

    Unit* raw = unit.get();
    std::string reason;
    if (!field_.tryAddUnit(std::move(unit), &reason)) {
        std::cout << "[Base] Отказ: " << reason << "\n";
        return false; // частичной регистрации нет
    }

    raw->subscribe(this);
    units_[raw->id()] = raw;
    std::cout << "[Base] Создан юнит #" << raw->id() << " (" << raw->name()
              << ") на (" << pos.x << "," << pos.y << "), занято "
              << currentUnits() << "/" << maxUnits_ << "\n";
    return true;
}

bool Base::removeUnit(int unitId) {
    const auto it = units_.find(unitId);
    if (it == units_.end()) {
        std::cout << "[Base] Отказ: юнит #" << unitId << " не принадлежит базе\n";
        return false;
    }

    it->second->unsubscribe(this);
    const bool removed = field_.removeUnitById(unitId);
    units_.erase(it);
    if (removed) {
        std::cout << "[Base] Юнит #" << unitId << " снят с поля, занято "
                  << currentUnits() << "/" << maxUnits_ << "\n";
    }
    return removed;
}

void Base::onUnitEvent(const UnitEvent& event) {
    switch (event.type) {
    case EventType::Damaged:
        std::cout << "[Base] Лог: юнит #" << event.unitId << " получил "
                  << event.damage << " урона\n";
        break;

    case EventType::Destroyed: {
        // Освобождение лимита ровно один раз: запись удаляется из учёта,
        // повторное событие Destroyed от того же юнита уже не придёт.
        const auto it = units_.find(event.unitId);
        if (it != units_.end()) {
            units_.erase(it);
            std::cout << "[Base] Юнит #" << event.unitId << " погиб, лимит освобождён ("
                      << currentUnits() << "/" << maxUnits_ << ")\n";
        }
        break;
    }

    case EventType::Removed: {
        const auto it = units_.find(event.unitId);
        if (it != units_.end()) {
            units_.erase(it);
            std::cout << "[Base] Юнит #" << event.unitId << " удалён с поля\n";
        }
        break;
    }

    case EventType::ResourceGained:
        addResources(event.amount);
        std::cout << "[Base] Получено " << event.amount << " ресурсов, всего: "
                  << resources_ << "\n";
        break;

    case EventType::Created:
    default:
        break;
    }
}
