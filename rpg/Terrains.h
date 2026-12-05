#pragma once
#include "Terrain.h"

// Правила ландшафта (см. README):
//   Равнина  — скорость ×1, бонус защиты 0, проходима всем;
//   Лес      — скорость ×0.5, бонус защиты +5, недоступен коннице;
//   Болото   — скорость ×0.25, бонус 0, проходимо всем (замедление);
//   Горы     — непроходимы для всех существующих видов (логический отказ).
class Plain : public Terrain {
public:
    bool isPassable() const override { return true; }
    double getSpeedMultiplier() const override { return 1.0; }
    int getDefenseBonus() const override { return 0; }
    char getSymbol() const override { return '*'; }
    const char* name() const override { return "Plain"; }
};

class Forest : public Terrain {
public:
    bool isPassable() const override { return true; }

    // Тяжёлая конница в лесу не проходит.
    bool canEnter(const Unit& unit) const override {
        return unit.category() != UnitCategory::Cavalry;
    }

    double getSpeedMultiplier() const override { return 0.5; }
    int getDefenseBonus() const override { return 5; }
    char getSymbol() const override { return '^'; }
    const char* name() const override { return "Forest"; }
};

class Swamp : public Terrain {
public:
    bool isPassable() const override { return true; }
    double getSpeedMultiplier() const override { return 0.25; }
    int getDefenseBonus() const override { return 0; }
    char getSymbol() const override { return '~'; }
    const char* name() const override { return "Swamp"; }
};

class Mountain : public Terrain {
public:
    bool isPassable() const override { return false; }

    // Пока в проекте нет юнитов со способностью «полёт/альпинизм»
    // (вводить мага/летающего только ради гор не требуется), горы закрыты всем.
    bool canEnter(const Unit& unit) const override {
        (void)unit;
        return false;
    }

    double getSpeedMultiplier() const override { return 0.0; }
    int getDefenseBonus() const override { return 0; }
    char getSymbol() const override { return 'M'; }
    const char* name() const override { return "Mountain"; }
};
