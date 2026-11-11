#pragma once
#include <memory>
#include <string>
#include <ostream>
#include "Position.h"
#include "Health.h"
#include "Armor.h"
#include "Attack.h"

class Unit {
protected:
    Position pos_;
    Health health_;
    Armor armor_;
    Attack attack_;
    std::string name_;

public:
    Unit(Position pos, Health health, Armor armor, Attack attack, std::string name)
        : pos_(pos), health_(health), armor_(armor), attack_(attack), name_(std::move(name)) {
    }

    virtual ~Unit() = default;                       // критично для unique_ptr<Unit>

    virtual char symbol() const = 0;

    virtual std::unique_ptr<Unit> clone() const = 0; // паттерн Prototype через клон
    virtual void print(std::ostream& os) const = 0;

    Position position() const { return pos_; }
    void setPosition(Position p) { pos_ = p; }

    const std::string& name() const { return name_; }
    const Health& health() const { return health_; }
    const Armor& armor() const { return armor_; }
    const Attack& attack() const { return attack_; }

    bool isAlive() const { return !health_.isZero(); }

    void takeDamage(int rawDamage) {
        health_.decrease(armor_.reduceDamage(rawDamage));
    }

    // Полиморфная атака: Attack учитывает Armor цели
    void attackTarget(Unit& target) {
        int dmg = attack_.calculateDamage(target.armor_);
        target.health_.decrease(dmg);
    }
};