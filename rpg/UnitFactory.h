#pragma once
#include <memory>

#include "Units.h"

// Порождающий паттерн: каждая конкретная фабрика отвечает за своё семейство
// (категорию) и создаёт два вида юнитов. Фабричный метод здесь — пара
// createLight/createHeavy, общий создатель — UnitFactory.
class UnitFactory {
public:
    virtual ~UnitFactory() = default;

    virtual std::unique_ptr<Unit> createLight(Position pos) const = 0;
    virtual std::unique_ptr<Unit> createHeavy(Position pos) const = 0;
};

class InfantryFactory : public UnitFactory {
public:
    std::unique_ptr<Unit> createLight(Position pos) const override {
        return std::make_unique<Swordsman>(pos);
    }
    std::unique_ptr<Unit> createHeavy(Position pos) const override {
        return std::make_unique<Spearman>(pos);
    }
};

class ArcherFactory : public UnitFactory {
public:
    std::unique_ptr<Unit> createLight(Position pos) const override {
        return std::make_unique<LightArcher>(pos);
    }
    std::unique_ptr<Unit> createHeavy(Position pos) const override {
        return std::make_unique<HeavyArcher>(pos);
    }
};

class CavalryFactory : public UnitFactory {
public:
    std::unique_ptr<Unit> createLight(Position pos) const override {
        return std::make_unique<Cataphract>(pos);
    }
    std::unique_ptr<Unit> createHeavy(Position pos) const override {
        return std::make_unique<HorseArcher>(pos);
    }
};
