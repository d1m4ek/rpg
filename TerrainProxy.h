#pragma once
#include <iostream>
#include <memory>
#include "Terrain.h"

class TerrainProxy : public Terrain {
    std::shared_ptr<Terrain> realTerrain_;
public:
    explicit TerrainProxy(std::shared_ptr<Terrain> terrain)
        : realTerrain_(std::move(terrain)) {
    }

    bool isPassable() const override {
        bool result = realTerrain_->isPassable();
        if (!result) {
            std::cout << "[Proxy] Проход заблокирован!" << std::endl;
        }
        return result;
    }
    double getSpeedMultiplier() const override { return realTerrain_->getSpeedMultiplier(); }
    int getDefenseBonus() const override { return realTerrain_->getDefenseBonus(); }
    char getSymbol() const override { return realTerrain_->getSymbol(); }
};