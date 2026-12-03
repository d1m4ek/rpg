#pragma once
#include "Terrain.h"

class Plain : public Terrain {
public:
    bool isPassable() const override { return true; }
    double getSpeedMultiplier() const override { return 1.0; }
    int getDefenseBonus() const override { return 0; }
    char getSymbol() const override { return '*'; }
};

class Forest : public Terrain {
public:
    bool isPassable() const override { return true; }
    double getSpeedMultiplier() const override { return 0.5; }
    int getDefenseBonus() const override { return 5; }
    char getSymbol() const override { return '^'; }
};

class Swamp : public Terrain {
public:
    bool isPassable() const override { return true; }
    double getSpeedMultiplier() const override { return 0.25; }
    int getDefenseBonus() const override { return 0; }
    char getSymbol() const override { return '~'; }
};