#include "Base.h"

#include <iostream>
#include <sstream>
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

bool Base::createUnit(const UnitFactory& factory, bool isLight, Position pos,
                      std::string* reason) {
    auto fail = [&](const std::string& message) {
        if (reason) {
            *reason = message;
            return false;
        }
        std::cout << "[Base] Отказ: " << message << "\n";
        return false;
    };

    if (currentUnits() >= maxUnits_) {
        return fail("лимит юнитов исчерпан (" + std::to_string(currentUnits()) + "/" +
                    std::to_string(maxUnits_) + ")");
    }

    std::unique_ptr<Unit> unit = isLight ? factory.createLight(pos) : factory.createHeavy(pos);
    if (!unit) return fail("фабрика не создала юнита");

    Unit* raw = unit.get();
    std::string fieldReason;
    if (!field_.tryAddUnit(std::move(unit), &fieldReason)) {
        return fail(fieldReason);
    }

    raw->subscribe(this);
    raw->setLogger(logger_);
    units_[raw->id()] = raw;

    {
        std::ostringstream os;
        os << "base: created unit " << *raw << " at (" << pos.x << "," << pos.y << ")";
        logEvent("INFO", "BASE", os.str());
    }

    const std::string message = "Создан юнит #" + std::to_string(raw->id()) + " (" +
                                raw->name() + ") на (" + std::to_string(pos.x) + "," +
                                std::to_string(pos.y) + "), занято " +
                                std::to_string(currentUnits()) + "/" +
                                std::to_string(maxUnits_);
    if (reason) {
        *reason = message;
    } else {
        std::cout << "[Base] " << message << "\n";
    }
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
        logEvent("INFO", "BASE", "removed unit #" + std::to_string(unitId) +
                                 ", units " + std::to_string(currentUnits()) + "/" +
                                 std::to_string(maxUnits_));
        std::cout << "[Base] Юнит #" << unitId << " снят с поля, занято "
                  << currentUnits() << "/" << maxUnits_ << "\n";
    }
    return removed;
}

void Base::applyDamage(int amount) {
    if (health_ <= 0 || amount <= 0) return;
    health_ -= amount;
    if (health_ < 0) health_ = 0;
    logEvent(health_ == 0 ? "ALERT" : "WARNING", "BASE",
             "base takes " + std::to_string(amount) + " damage, health " +
                 std::to_string(health_));
    if (health_ == 0) {
        logEvent("ALERT", "BASE", "base destroyed!");
    }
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
        {
            std::ostringstream os;
            os << "unit #" << event.unitId << " collected " << event.amount
               << " resources, base total " << resources_;
            logEvent("INFO", "ENV", os.str());
        }
        std::cout << "[Base] Получено " << event.amount << " ресурсов, всего: "
                  << resources_ << "\n";
        break;

    case EventType::Created:
    default:
        break;
    }
}
