#pragma once
#include <memory>
#include <stdexcept>
#include "Units.h"

enum class UnitType {
    Swordsman, Spearman,
    LightArcher, HeavyArcher,
    Cataphract, HorseArcher
};

class UnitFactory {
public:
    virtual ~UnitFactory() = default;
    virtual std::unique_ptr<Unit> createUnit(UnitType type, Position pos) const = 0;
};

class InfantryFactory : public UnitFactory {
public:
    std::unique_ptr<Unit> createUnit(UnitType type, Position pos) const override {
        switch (type) {
        case UnitType::Swordsman: return std::make_unique<Swordsman>(pos);
        case UnitType::Spearman:  return std::make_unique<Spearman>(pos);
        default: throw std::invalid_argument("InfantryFactory: unsupported type");
        }
    }
};

class ArcherFactory : public UnitFactory {
public:
    std::unique_ptr<Unit> createUnit(UnitType type, Position pos) const override {
        switch (type) {
        case UnitType::LightArcher: return std::make_unique<LightArcher>(pos);
        case UnitType::HeavyArcher: return std::make_unique<HeavyArcher>(pos);
        default: throw std::invalid_argument("ArcherFactory: unsupported type");
        }
    }
};

class CavalryFactory : public UnitFactory {
public:
    std::unique_ptr<Unit> createUnit(UnitType type, Position pos) const override {
        switch (type) {
        case UnitType::Cataphract:  return std::make_unique<Cataphract>(pos);
        case UnitType::HorseArcher: return std::make_unique<HorseArcher>(pos);
        default: throw std::invalid_argument("CavalryFactory: unsupported type");
        }
    }
};