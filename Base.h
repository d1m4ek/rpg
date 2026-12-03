#pragma once
#include "Observer.h"
#include "GameField.h"
#include "UnitFactory.h"

class Base : public IObserver {
    int health_;
    int maxUnits_;
    int defenseLevel_;
    int resources_;
    int currentUnits_;
    GameField& field_;

public:
    Base(GameField& field, int health, int maxUnits, int defense, int resources);
    ~Base() override;
    void createUnit(const UnitFactory& factory, bool isLight, Position pos);
    void removeUnit(int unitId);
    void onUnitEvent(const UnitEvent& event) override;
};