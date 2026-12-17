#pragma once
#include <map>
#include <ostream>

#include "GameField.h"
#include "Logger.h"
#include "Observer.h"
#include "UnitFactory.h"

// База: создаёт юнитов через прежние фабрики, наблюдает за ними и ведёт учёт.
// Учёт — это множество живых юнитов по ID (не счётчик и не копии юнитов),
// поэтому освобождение лимита происходит ровно один раз на событие гибели.
class Base : public IObserver {
    int health_;
    int maxUnits_;
    int defenseLevel_;
    int resources_;
    GameField& field_;
    std::map<int, Unit*> units_;
    std::shared_ptr<ILogger> logger_;

    void logEvent(const std::string& level, const std::string& source, const std::string& message) const {
        if (logger_) logger_->log(LogEvent(level, source, message));
    }

public:
    Base(GameField& field, int health, int maxUnits, int defenseLevel, int resources);
    ~Base() override;

    Base(const Base&) = delete;
    Base& operator=(const Base&) = delete;

    // Возвращает false, если лимит исчерпан, клетка занята или ландшафт не пропускает.
    // При отказе ни юнит, ни запись в учёте не остаются.
    // reason != nullptr — вызывающий сам показывает сообщение (без печати в консоль).
    bool createUnit(const UnitFactory& factory, bool isLight, Position pos,
                    std::string* reason = nullptr);
    bool removeUnit(int unitId);

    void onUnitEvent(const UnitEvent& event) override;

    int health() const { return health_; }
    int maxUnits() const { return maxUnits_; }
    int currentUnits() const { return static_cast<int>(units_.size()); }
    int defenseLevel() const { return defenseLevel_; }
    int resources() const { return resources_; }
    void addResources(int amount) { if (amount > 0) resources_ += amount; }

    // Единый учёт ресурсов: любые траты проходят только через эту операцию.
    bool spendResources(int amount) {
        if (amount <= 0 || resources_ < amount) return false;
        resources_ -= amount;
        return true;
    }

    // Поле, на котором стоит база (для демонстраций и проверок).
    GameField& field() const { return field_; }

    void setLogger(std::shared_ptr<ILogger> logger) { logger_ = std::move(logger); }

    // Урон базе (для события уничтожения базы); здоровье не уходит в минус.
    void applyDamage(int amount);
};

inline std::ostream& operator<<(std::ostream& os, const Base& base) {
    os << "Base(health=" << base.health() << ", units=" << base.currentUnits() << "/"
       << base.maxUnits() << ", resources=" << base.resources() << ")";
    return os;
}
