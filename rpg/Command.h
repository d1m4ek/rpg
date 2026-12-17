#pragma once
#include <string>

#include "Position.h"

class GameFacade;

// Результат обработки строки ввода цепочкой обязанностей.
struct CommandOutcome {
    bool handled = false;   // цепочка распознала команду (иначе — неизвестная)
    bool ok = false;        // команда выполнена
    std::string message;    // сообщение пользователю
};

// Command: действие пользователя — объект с параметрами. Команда не знает
// бизнес-логики, она обращается к прикладному входу (GameFacade), который
// делегирует сценарий медиатору. Парсер только создаёт команду.
class Command {
public:
    virtual ~Command() = default;
    virtual const char* name() const = 0;
    virtual bool execute(GameFacade& facade, std::string& message) = 0;
};

class CreateUnitCommand : public Command {
    std::string type_;
    Position pos_;
public:
    CreateUnitCommand(std::string type, Position pos) : type_(std::move(type)), pos_(pos) {}
    const char* name() const override { return "create"; }
    bool execute(GameFacade& facade, std::string& message) override;
};

class MoveUnitCommand : public Command {
    int unitId_;
    Position pos_;
public:
    MoveUnitCommand(int unitId, Position pos) : unitId_(unitId), pos_(pos) {}
    const char* name() const override { return "move"; }
    bool execute(GameFacade& facade, std::string& message) override;
};

class AttackCommand : public Command {
    int attackerId_;
    int targetId_;
public:
    AttackCommand(int attackerId, int targetId) : attackerId_(attackerId), targetId_(targetId) {}
    const char* name() const override { return "attack"; }
    bool execute(GameFacade& facade, std::string& message) override;
};

class CollectResourceCommand : public Command {
    int unitId_;
    Position pos_;
public:
    CollectResourceCommand(int unitId, Position pos) : unitId_(unitId), pos_(pos) {}
    const char* name() const override { return "collect"; }
    bool execute(GameFacade& facade, std::string& message) override;
};

class HealCommand : public Command {
    int unitId_;
public:
    explicit HealCommand(int unitId) : unitId_(unitId) {}
    const char* name() const override { return "heal"; }
    bool execute(GameFacade& facade, std::string& message) override;
};

class BuildBuildingCommand : public Command {
    std::string type_;
    Position pos_;
public:
    BuildBuildingCommand(std::string type, Position pos) : type_(std::move(type)), pos_(pos) {}
    const char* name() const override { return "build"; }
    bool execute(GameFacade& facade, std::string& message) override;
};

class ResearchCommand : public Command {
    std::string upgrade_;
public:
    explicit ResearchCommand(std::string upgrade) : upgrade_(std::move(upgrade)) {}
    const char* name() const override { return "research"; }
    bool execute(GameFacade& facade, std::string& message) override;
};

class DistributeResourcesCommand : public Command {
    int amount_;
    int buildingId_;
public:
    DistributeResourcesCommand(int amount, int buildingId)
        : amount_(amount), buildingId_(buildingId) {}
    const char* name() const override { return "distribute"; }
    bool execute(GameFacade& facade, std::string& message) override;
};

class ProduceUnitCommand : public Command {
    std::string type_;
    int buildingId_;
public:
    ProduceUnitCommand(std::string type, int buildingId)
        : type_(std::move(type)), buildingId_(buildingId) {}
    const char* name() const override { return "produce"; }
    bool execute(GameFacade& facade, std::string& message) override;
};

class StatsCommand : public Command {
    std::string scope_;
public:
    explicit StatsCommand(std::string scope) : scope_(std::move(scope)) {}
    const char* name() const override { return "stats"; }
    bool execute(GameFacade& facade, std::string& message) override;
};

class SetLoggerCommand : public Command {
    std::string type_;
    std::string argument_;
public:
    SetLoggerCommand(std::string type, std::string argument)
        : type_(std::move(type)), argument_(std::move(argument)) {}
    const char* name() const override { return "set_logger"; }
    bool execute(GameFacade& facade, std::string& message) override;
};

class SetFormatCommand : public Command {
    std::string format_;
public:
    explicit SetFormatCommand(std::string format) : format_(std::move(format)) {}
    const char* name() const override { return "set_format"; }
    bool execute(GameFacade& facade, std::string& message) override;
};
