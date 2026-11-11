#pragma once
#include "Unit.h"

class Swordsman : public Unit {
public:
    explicit Swordsman(Position pos = { 0, 0 })
        : Unit(pos, Health(100), Armor(10), Attack(15), "Swordsman") {
    }

    std::unique_ptr<Unit> clone() const override {
        return std::make_unique<Swordsman>(*this);
    }
    void print(std::ostream& os) const override {
        os << name_ << " at (" << pos_.x << "," << pos_.y << ") HP=" << health_.value();
    }
    char symbol() const override { return 'S'; }
};

class Spearman : public Unit {
public:
    explicit Spearman(Position pos = { 0, 0 })
        : Unit(pos, Health(90), Armor(8), Attack(18), "Spearman") {
    }

    std::unique_ptr<Unit> clone() const override {
        return std::make_unique<Spearman>(*this);
    }
    void print(std::ostream& os) const override {
        os << name_ << " at (" << pos_.x << "," << pos_.y << ") HP=" << health_.value();
    }
    char symbol() const override { return 'P'; } // P - Pike/Spearman
};

class LightArcher : public Unit {
public:
    explicit LightArcher(Position pos = { 0, 0 })
        : Unit(pos, Health(70), Armor(4), Attack(20), "LightArcher") {
    }

    std::unique_ptr<Unit> clone() const override {
        return std::make_unique<LightArcher>(*this);
    }
    void print(std::ostream& os) const override {
        os << name_ << " at (" << pos_.x << "," << pos_.y << ") HP=" << health_.value();
    }
    char symbol() const override { return 'a'; } // a - light Archer
};

class HeavyArcher : public Unit {
public:
    explicit HeavyArcher(Position pos = { 0, 0 })
        : Unit(pos, Health(80), Armor(7), Attack(16), "HeavyArcher") {
    }

    std::unique_ptr<Unit> clone() const override {
        return std::make_unique<HeavyArcher>(*this);
    }
    void print(std::ostream& os) const override {
        os << name_ << " at (" << pos_.x << "," << pos_.y << ") HP=" << health_.value();
    }
    char symbol() const override { return 'A'; } // A - heavy Archer
};

class Cataphract : public Unit {
public:
    explicit Cataphract(Position pos = { 0, 0 })
        : Unit(pos, Health(120), Armor(18), Attack(22), "Cataphract") {
    }

    std::unique_ptr<Unit> clone() const override {
        return std::make_unique<Cataphract>(*this);
    }
    void print(std::ostream& os) const override {
        os << name_ << " at (" << pos_.x << "," << pos_.y << ") HP=" << health_.value();
    }
    char symbol() const override { return 'C'; }
};

class HorseArcher : public Unit {
public:
    explicit HorseArcher(Position pos = { 0, 0 })
        : Unit(pos, Health(95), Armor(10), Attack(19), "HorseArcher") {
    }

    std::unique_ptr<Unit> clone() const override {
        return std::make_unique<HorseArcher>(*this);
    }
    void print(std::ostream& os) const override {
        os << name_ << " at (" << pos_.x << "," << pos_.y << ") HP=" << health_.value();
    }
    char symbol() const override { return 'H'; }
};