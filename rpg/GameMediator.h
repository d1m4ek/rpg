#pragma once
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "Base.h"
#include "Building.h"
#include "GameField.h"
#include "Logger.h"
#include "UnitFactory.h"

// Mediator: знает, как объекты участвуют в сценарии (создать юнита, построить
// здание, исследовать, распределить ресурсы, произвести юнита), но не заменяет
// их логику: поле двигает, база считает лимит и ресурсы, юнит рассчитывает урон,
// здание хранит запас. Ни один из этих классов не хранит указатель на медиатор.
class GameMediator {
public:
    GameMediator(GameField& field, Base& base);

    bool createUnit(const std::string& type, Position pos, std::string& message);
    bool moveUnit(int unitId, Position pos, std::string& message);
    bool attack(int attackerId, int targetId, std::string& message);
    bool collectResource(int unitId, Position pos, std::string& message);
    bool heal(int unitId, std::string& message);
    bool buildBuilding(const std::string& type, Position pos, std::string& message);
    bool research(const std::string& upgrade, std::string& message);
    bool distributeResources(int amount, int buildingId, std::string& message);
    bool produceUnit(const std::string& type, int buildingId, std::string& message);
    bool getStats(const std::string& scope, std::string& message) const;

    std::string helpText() const;

    // Подключает журнал ко всему сценарию: поле, база, юниты и посредник.
    void setLogger(std::shared_ptr<ILogger> logger);

    GameField& field() { return field_; }
    Base& base() { return base_; }

private:
    void logEvent(const std::string& level, const std::string& source, const std::string& message) const {
        if (logger_) logger_->log(LogEvent(level, source, message));
    }

    const UnitFactory* resolveFactory(const std::string& type, bool& isLight) const;
    bool findFreeCellNear(Position center, Position& out) const;
    Building* findBuilding(int id) const;
    int buildingIdAt(Position pos) const;
    int researchLevel(const std::string& name) const;
    std::string statsText(const std::string& scope) const;

    GameField& field_;
    Base& base_;
    InfantryFactory infantryFactory_;
    ArcherFactory archerFactory_;
    CavalryFactory cavalryFactory_;
    std::vector<std::unique_ptr<Building>> buildings_;
    std::map<std::string, int> research_;
    int nextBuildingId_ = 1;
    std::shared_ptr<ILogger> logger_;
};
