#pragma once
#include <memory>
#include <string>
#include <ostream>
#include <vector>
#include <algorithm>
#include <iostream>
#include "Position.h"
#include "Health.h"
#include "Armor.h"
#include "Attack.h"
#include "Observer.h"

class Unit : public IObservable {
protected:
    static int nextId_;
    int id_;
    bool isDead_;
    Position pos_;
    Health health_;
    Armor armor_;
    Attack attack_;
    std::string name_;
    std::vector<IObserver*> observers_;

public:
    Unit(Position pos, Health health, Armor armor, Attack attack, std::string name)
        : id_(nextId_++), isDead_(false), pos_(pos), health_(health), armor_(armor), attack_(attack), name_(std::move(name)) {
        // Уведомляем о создании (пока никто не подписан, но для порядка)
        notify({ EventType::Created, id_, 0 });
    }

    virtual ~Unit() = default;

    virtual std::unique_ptr<Unit> clone() const = 0;
    virtual void print(std::ostream& os) const = 0;
    virtual char symbol() const = 0;

    int id() const { return id_; }
    Position position() const { return pos_; }
    void setPosition(Position p) { pos_ = p; }
    const std::string& name() const { return name_; }
    const Health& health() const { return health_; }
    const Armor& armor() const { return armor_; }
    const Attack& attack() const { return attack_; }

    bool isAlive() const { return !isDead_ && !health_.isZero(); }

    void takeDamage(int finalDamage) {
        if (isDead_ || finalDamage <= 0) return;

        health_.decrease(finalDamage);
        notify({ EventType::Damaged, id_, finalDamage });

        if (health_.isZero()) {
            isDead_ = true;
            notify({ EventType::Destroyed, id_, 0 });
        }
    }

    void heal(int amount) {
        if (isDead_) return;
        health_.increase(amount);
        std::cout << "[Unit] " << name_ << " вылечен на " << amount << " HP (текущее: " << health_.value() << ")\n";
    }

    void attackTarget(Unit& target) {
        int dmg = attack_.calculateDamage(target.armor_);
        target.takeDamage(dmg);
    }

    // Реализация IObservable
    void subscribe(IObserver* observer) override {
        observers_.push_back(observer);
    }
    void unsubscribe(IObserver* observer) override {
        observers_.erase(std::remove(observers_.begin(), observers_.end(), observer), observers_.end());
    }
    void notify(const UnitEvent& event) override {
        for (auto* obs : observers_) {
            obs->onUnitEvent(event);
        }
    }
};

// Инициализация статического поля (вынеси в Unit.cpp или оставь тут, если инклюдишь один раз)
inline int Unit::nextId_ = 1;