#pragma once
#include <iostream>
#include <memory>
#include <string>

#include "Terrain.h"

// Прокси имеет тот же контракт, что и Terrain: проверяет разрешённое
// действие (вход юнита в клетку) и делегирует расчёт модификаторов
// реальному ландшафту. Кеша нет — все расчёты чистые, поэтому устаревания
// значений не возникает.
class TerrainProxy : public Terrain {
    std::shared_ptr<Terrain> realTerrain_;

public:
    explicit TerrainProxy(std::shared_ptr<Terrain> terrain)
        : realTerrain_(std::move(terrain)) {
        if (!realTerrain_) throw std::invalid_argument("TerrainProxy: null terrain");
    }

    bool isPassable() const override {
        return realTerrain_->isPassable();
    }

    bool canEnter(const Unit& unit) const override {
        const bool allowed = realTerrain_->canEnter(unit);
        std::cout << "[Proxy] " << realTerrain_->name() << ": вход " << unit.name()
                  << " (" << unit.categoryName() << ") "
                  << (allowed ? "разрешён" : "запрещён") << "\n";
        return allowed;
    }

    double getSpeedMultiplier() const override {
        return realTerrain_->getSpeedMultiplier();
    }

    int getDefenseBonus() const override {
        return realTerrain_->getDefenseBonus();
    }

    char getSymbol() const override {
        return realTerrain_->getSymbol();
    }

    const char* name() const override {
        return realTerrain_->name();
    }

    const Terrain* target() const { return realTerrain_.get(); }
};
