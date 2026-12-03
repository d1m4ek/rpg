#include "Base.h"
#include <iostream>

Base::Base(GameField& field, int health, int maxUnits, int defense, int resources)
    : field_(field), health_(health), maxUnits_(maxUnits),
    defenseLevel_(defense), resources_(resources), currentUnits_(0) {
}

Base::~Base() {
    // Отписываемся от всех текущих юнитов на поле
    for (size_t i = 0; i < field_.unitCount(); ++i) {
        Unit* unit = field_.unitAt(i);
        if (unit) {
            unit->unsubscribe(this);
        }
    }
}

void Base::createUnit(const UnitFactory& factory, bool isLight, Position pos) {
    if (currentUnits_ >= maxUnits_) {
        std::cout << "[Base] Ошибка: лимит юнитов исчерпан!\n";
        return;
    }

    auto unit = isLight ? factory.createLight(pos) : factory.createHeavy(pos);

    try {
        field_.addUnit(std::move(unit));
    }
    catch (const std::exception& e) {
        std::cout << "[Base] Не удалось создать юнита: " << e.what() << "\n";
        return;
    }

    Unit* newUnit = field_.unitAt(field_.unitCount() - 1);
    newUnit->subscribe(this);
    currentUnits_++;
    std::cout << "[Base] Создан юнит #" << newUnit->id() << " (" << newUnit->name() << ")\n";
}

void Base::onUnitEvent(const UnitEvent& event) {
    if (event.type == EventType::Damaged) {
        std::cout << "[Base] Лог: Юнит #" << event.unitId << " получил " << event.damage << " урона.\n";
    }
    else if (event.type == EventType::Destroyed) {
        std::cout << "[Base] Юнит #" << event.unitId << " погиб. Освобождаю лимит.\n";
        if (currentUnits_ > 0) currentUnits_--;
    }
}

void Base::removeUnit(int unitId) {
    for (size_t i = 0; i < field_.unitCount(); ++i) {
        Unit* unit = field_.unitAt(i);
        if (unit && unit->id() == unitId) {
            unit->takeDamage(9999); // Убиваем, чтобы сработал Observer и снял лимит
            field_.removeUnitAt(unit->position());
            std::cout << "[Base] Юнит #" << unitId << " принудительно удален.\n";
            return;
        }
    }
}