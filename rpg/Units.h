#pragma once
#include <memory>
#include <ostream>

#include "Unit.h"

// Три категории × два конкретных вида. Статы — общие характеристики вида,
// текущее здоровье/позиция/баффы у каждого экземпляра свои.

class Swordsman : public Unit {
public:
    explicit Swordsman(Position pos = { 0, 0 })
        : Unit(pos, Health(100), Armor(10), Attack(18), "Swordsman", UnitCategory::Infantry, 3) {}

    std::unique_ptr<Unit> clone() const override { return std::make_unique<Swordsman>(*this); }

    void print(std::ostream& os) const override {
        os << name() << " #" << id() << " (" << categoryName() << ") at ("
           << position().x << "," << position().y << ") HP=" << healthValue() << "/"
           << maxHealth() << " ATK=" << effectiveAttack() << " ARM=" << effectiveArmor();
        if (hasBuff()) os << " [buff " << buffTurns() << "]";
    }
    char symbol() const override { return 'S'; }
};

class Spearman : public Unit {
public:
    explicit Spearman(Position pos = { 0, 0 })
        : Unit(pos, Health(90), Armor(8), Attack(20), "Spearman", UnitCategory::Infantry, 3) {}

    std::unique_ptr<Unit> clone() const override { return std::make_unique<Spearman>(*this); }

    void print(std::ostream& os) const override {
        os << name() << " #" << id() << " (" << categoryName() << ") at ("
           << position().x << "," << position().y << ") HP=" << healthValue() << "/"
           << maxHealth() << " ATK=" << effectiveAttack() << " ARM=" << effectiveArmor();
        if (hasBuff()) os << " [buff " << buffTurns() << "]";
    }
    char symbol() const override { return 'P'; }
};

class LightArcher : public Unit {
public:
    explicit LightArcher(Position pos = { 0, 0 })
        : Unit(pos, Health(70), Armor(4), Attack(22), "LightArcher", UnitCategory::Archer, 4) {}

    std::unique_ptr<Unit> clone() const override { return std::make_unique<LightArcher>(*this); }

    void print(std::ostream& os) const override {
        os << name() << " #" << id() << " (" << categoryName() << ") at ("
           << position().x << "," << position().y << ") HP=" << healthValue() << "/"
           << maxHealth() << " ATK=" << effectiveAttack() << " ARM=" << effectiveArmor();
        if (hasBuff()) os << " [buff " << buffTurns() << "]";
    }
    char symbol() const override { return 'a'; }
};

class HeavyArcher : public Unit {
public:
    explicit HeavyArcher(Position pos = { 0, 0 })
        : Unit(pos, Health(80), Armor(7), Attack(18), "HeavyArcher", UnitCategory::Archer, 2) {}

    std::unique_ptr<Unit> clone() const override { return std::make_unique<HeavyArcher>(*this); }

    void print(std::ostream& os) const override {
        os << name() << " #" << id() << " (" << categoryName() << ") at ("
           << position().x << "," << position().y << ") HP=" << healthValue() << "/"
           << maxHealth() << " ATK=" << effectiveAttack() << " ARM=" << effectiveArmor();
        if (hasBuff()) os << " [buff " << buffTurns() << "]";
    }
    char symbol() const override { return 'A'; }
};

class Cataphract : public Unit {
public:
    explicit Cataphract(Position pos = { 0, 0 })
        : Unit(pos, Health(120), Armor(18), Attack(24), "Cataphract", UnitCategory::Cavalry, 5) {}

    std::unique_ptr<Unit> clone() const override { return std::make_unique<Cataphract>(*this); }

    void print(std::ostream& os) const override {
        os << name() << " #" << id() << " (" << categoryName() << ") at ("
           << position().x << "," << position().y << ") HP=" << healthValue() << "/"
           << maxHealth() << " ATK=" << effectiveAttack() << " ARM=" << effectiveArmor();
        if (hasBuff()) os << " [buff " << buffTurns() << "]";
    }
    char symbol() const override { return 'C'; }
};

class HorseArcher : public Unit {
public:
    explicit HorseArcher(Position pos = { 0, 0 })
        : Unit(pos, Health(95), Armor(10), Attack(20), "HorseArcher", UnitCategory::Cavalry, 4) {}

    std::unique_ptr<Unit> clone() const override { return std::make_unique<HorseArcher>(*this); }

    void print(std::ostream& os) const override {
        os << name() << " #" << id() << " (" << categoryName() << ") at ("
           << position().x << "," << position().y << ") HP=" << healthValue() << "/"
           << maxHealth() << " ATK=" << effectiveAttack() << " ARM=" << effectiveArmor();
        if (hasBuff()) os << " [buff " << buffTurns() << "]";
    }
    char symbol() const override { return 'H'; }
};
