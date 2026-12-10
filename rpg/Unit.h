#pragma once
#include <algorithm>
#include <memory>
#include <ostream>
#include <string>
#include <vector>

#include "Armor.h"
#include "Attack.h"
#include "Health.h"
#include "Observer.h"
#include "Position.h"

// Категория юнита. Нужна, чтобы стратегии и правила ландшафта выбирались
// по возможностям юнита, а не по символу на карте.
enum class UnitCategory { Infantry, Archer, Cavalry };

inline const char* toString(UnitCategory category) {
    switch (category) {
    case UnitCategory::Infantry: return "Infantry";
    case UnitCategory::Archer:   return "Archer";
    case UnitCategory::Cavalry:  return "Cavalry";
    }
    return "Unknown";
}

// Абстрактный юнит: стабильный ID, категория, атрибуты и позиция через
// общий интерфейс. Подписки (observers_) НЕ копируются: клон поля — это
// отдельный мир, он не должен уведомлять чужую базу.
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
    UnitCategory category_;
    int attackBonus_ = 0;   // временный бафф
    int armorBonus_ = 0;    // временный бафф
    int buffTurns_ = 0;     // сколько ходов ещё действует бафф
    int moveRange_;         // базовая скорость в клетках
    int loot_ = 0;          // собранные юнитом ресурсы
    std::vector<IObserver*> observers_;

public:
    Unit(Position pos, Health health, Armor armor, Attack attack,
         std::string name, UnitCategory category, int moveRange)
        : id_(nextId_++), isDead_(false), pos_(pos), health_(health),
          armor_(armor), attack_(attack), name_(std::move(name)),
          category_(category), moveRange_(moveRange) {
    }

    // Копия состояния без подписок и с новым ID: независимый юнит.
    Unit(const Unit& other)
        : id_(nextId_++), isDead_(other.isDead_), pos_(other.pos_),
          health_(other.health_), armor_(other.armor_), attack_(other.attack_),
          name_(other.name_), category_(other.category_),
          attackBonus_(other.attackBonus_), armorBonus_(other.armorBonus_),
          buffTurns_(other.buffTurns_), moveRange_(other.moveRange_),
          loot_(other.loot_) {
    }

    Unit& operator=(const Unit&) = delete; // юнит — полиморфный объект, копируется через clone()

    virtual ~Unit() = default;

    virtual std::unique_ptr<Unit> clone() const = 0;
    virtual void print(std::ostream& os) const = 0;
    virtual char symbol() const = 0;

    int id() const { return id_; }
    Position position() const { return pos_; }
    void setPosition(Position p) { pos_ = p; }
    const std::string& name() const { return name_; }
    UnitCategory category() const { return category_; }
    const char* categoryName() const { return toString(category_); }

    const Health& health() const { return health_; }
    int healthValue() const { return health_.value(); }
    int maxHealth() const { return health_.max(); }
    int armorValue() const { return armor_.value(); }
    int attackValue() const { return attack_.value(); }
    int effectiveAttack() const { return attack_.value() + attackBonus_; }
    int effectiveArmor() const { return armor_.value() + armorBonus_; }
    int moveRange() const { return moveRange_; }
    int loot() const { return loot_; }

    bool isAlive() const { return !isDead_ && !health_.isZero(); }
    bool hasBuff() const { return buffTurns_ > 0; }
    int buffTurns() const { return buffTurns_; }

    // Возвращает true, если удар стал смертельным.
    bool takeDamage(int finalDamage) {
        if (isDead_ || finalDamage <= 0) return false;

        health_.decrease(finalDamage);
        notify(UnitEvent(EventType::Damaged, id_, finalDamage));

        if (health_.isZero()) {
            isDead_ = true;
            notify(UnitEvent(EventType::Destroyed, id_));
            return true;
        }
        return false;
    }

    // Возвращает фактически восстановленное здоровье.
    int heal(int amount) {
        if (isDead_ || amount <= 0) return 0;
        return health_.increase(amount);
    }

    void gainResources(int amount) {
        if (amount <= 0) return;
        loot_ += amount;
        notify(UnitEvent(EventType::ResourceGained, id_, 0, amount));
    }

    // Бафф заменяет предыдущий, а не складывается с ним бесконечно.
    void addBuff(int attackBonus, int armorBonus, int turns) {
        if (turns <= 0) return;
        attackBonus_ = attackBonus;
        armorBonus_ = armorBonus;
        buffTurns_ = turns;
    }

    void tickBuffs() {
        if (buffTurns_ <= 0) return;
        if (--buffTurns_ == 0) {
            attackBonus_ = 0;
            armorBonus_ = 0;
        }
    }

    // ЕДИНСТВЕННАЯ формула урона в проекте:
    //   damage = max(0, effectiveAttack + attackBonus - (effectiveArmor + terrainDefenseBonus))
    // Броня вычитается только здесь, поэтому Attack/Armor/Unit не дублируют расчёт.
    // attackBonus приходит из исследований, terrainDefenseBonus — из клетки цели.
    int dealDamageTo(Unit& target, int terrainDefenseBonus = 0, int attackBonus = 0) {
        if (!isAlive() || !target.isAlive()) return 0;
        int damage = effectiveAttack() + attackBonus - (target.effectiveArmor() + terrainDefenseBonus);
        if (damage < 0) damage = 0;
        target.takeDamage(damage);
        return damage;
    }

    void subscribe(IObserver* observer) override {
        if (!observer) return;
        if (std::find(observers_.begin(), observers_.end(), observer) == observers_.end()) {
            observers_.push_back(observer);
        }
    }

    void unsubscribe(IObserver* observer) override {
        observers_.erase(std::remove(observers_.begin(), observers_.end(), observer),
                         observers_.end());
    }

    void notify(const UnitEvent& event) override {
        for (IObserver* observer : observers_) {
            observer->onUnitEvent(event);
        }
    }
};

inline int Unit::nextId_ = 1;
