#pragma once
#include <string>

#include "Position.h"

// Здание занимает клетку поля и хранит запас материалов, переданных базой.
// Строительство/производство списывают ресурсы через единый учёт Base,
// здание лишь принимает уже выделенные ему материалы (distribute).
class Building {
protected:
    int id_;
    std::string type_;
    Position pos_;
    int maxHp_;
    int hp_;
    int stock_;

public:
    Building(int id, std::string type, Position pos, int maxHp)
        : id_(id), type_(std::move(type)), pos_(pos), maxHp_(maxHp), hp_(maxHp), stock_(0) {
    }

    virtual ~Building() = default;

    int id() const { return id_; }
    const std::string& type() const { return type_; }
    Position position() const { return pos_; }
    int hp() const { return hp_; }
    int maxHp() const { return maxHp_; }
    int stock() const { return stock_; }

    void addStock(int amount) { if (amount > 0) stock_ += amount; }

    bool takeStock(int amount) {
        if (amount <= 0 || stock_ < amount) return false;
        stock_ -= amount;
        return true;
    }

    virtual bool canProduce() const { return false; }
    virtual const char* produces() const { return ""; }
};

// Минимальная модель: казармы умеют производить юнитов через прежние фабрики.
class Barracks : public Building {
public:
    explicit Barracks(int id, Position pos) : Building(id, "barracks", pos, 300) {}

    bool canProduce() const override { return true; }
    const char* produces() const override { return "unit"; }
};
