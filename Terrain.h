#pragma once

class Terrain {
public:
    virtual ~Terrain() = default;
    virtual bool isPassable() const = 0;
    virtual double getSpeedMultiplier() const = 0;
    virtual int getDefenseBonus() const = 0;
    virtual char getSymbol() const = 0;
};