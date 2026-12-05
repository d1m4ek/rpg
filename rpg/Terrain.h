#pragma once

#include "Unit.h"

// Общий контракт ландшафта: логическая проходимость, множитель скорости
// и бонус защиты. Нейтральный множитель — ровно 1.0, непроходимость —
// отдельный логический результат (canEnter), а не множитель 0.
class Terrain {
public:
    virtual ~Terrain() = default;

    virtual bool isPassable() const = 0;

    // Можно ли этому юниту войти в клетку. Правила категорий (лес не
    // пропускает тяжёлую конницу и т.п.) реализуются в наследниках.
    virtual bool canEnter(const Unit& unit) const {
        (void)unit;
        return isPassable();
    }

    // Множитель скорости от базовой (1.0 — без замедления).
    virtual double getSpeedMultiplier() const = 0;

    // Бонус к броне юнита, стоящего в этой клетке.
    virtual int getDefenseBonus() const = 0;

    virtual char getSymbol() const = 0;
    virtual const char* name() const = 0;
};
