#pragma once
#include <string>

#include "Command.h"

class GameFacade;

// Chain of Responsibility: каждый обработчик распознаёт свою группу команд.
// Если команда не его — передаёт дальше. Если команда его, но аргументы
// неверные — возвращает понятную ошибку и НЕ продолжает цепочку
// (иначе ошибка выглядела бы как «неизвестная команда»).
class Handler {
protected:
    Handler* next_ = nullptr;
    GameFacade* facade_ = nullptr;

    CommandOutcome pass(const std::string& line);
    CommandOutcome run(Command& command);

    static CommandOutcome failure(const std::string& message);
    static CommandOutcome done(bool ok, const std::string& message);

public:
    explicit Handler(GameFacade* facade) : facade_(facade) {}
    virtual ~Handler() = default;

    void setNext(Handler* next) { next_ = next; }
    virtual CommandOutcome handle(const std::string& line) = 0;
    virtual const char* name() const = 0;
};

class HelpHandler : public Handler {
public:
    explicit HelpHandler(GameFacade* facade) : Handler(facade) {}
    CommandOutcome handle(const std::string& line) override;
    const char* name() const override { return "help"; }
};

class CreateHandler : public Handler {
public:
    explicit CreateHandler(GameFacade* facade) : Handler(facade) {}
    CommandOutcome handle(const std::string& line) override;
    const char* name() const override { return "create"; }
};

class MoveHandler : public Handler {
public:
    explicit MoveHandler(GameFacade* facade) : Handler(facade) {}
    CommandOutcome handle(const std::string& line) override;
    const char* name() const override { return "move"; }
};

class AttackHandler : public Handler {
public:
    explicit AttackHandler(GameFacade* facade) : Handler(facade) {}
    CommandOutcome handle(const std::string& line) override;
    const char* name() const override { return "attack"; }
};

class CollectHandler : public Handler {
public:
    explicit CollectHandler(GameFacade* facade) : Handler(facade) {}
    CommandOutcome handle(const std::string& line) override;
    const char* name() const override { return "collect"; }
};

class HealHandler : public Handler {
public:
    explicit HealHandler(GameFacade* facade) : Handler(facade) {}
    CommandOutcome handle(const std::string& line) override;
    const char* name() const override { return "heal"; }
};

class BuildHandler : public Handler {
public:
    explicit BuildHandler(GameFacade* facade) : Handler(facade) {}
    CommandOutcome handle(const std::string& line) override;
    const char* name() const override { return "build"; }
};

class ResearchHandler : public Handler {
public:
    explicit ResearchHandler(GameFacade* facade) : Handler(facade) {}
    CommandOutcome handle(const std::string& line) override;
    const char* name() const override { return "research"; }
};

class DistributeHandler : public Handler {
public:
    explicit DistributeHandler(GameFacade* facade) : Handler(facade) {}
    CommandOutcome handle(const std::string& line) override;
    const char* name() const override { return "distribute"; }
};

class ProduceHandler : public Handler {
public:
    explicit ProduceHandler(GameFacade* facade) : Handler(facade) {}
    CommandOutcome handle(const std::string& line) override;
    const char* name() const override { return "produce"; }
};

class StatsHandler : public Handler {
public:
    explicit StatsHandler(GameFacade* facade) : Handler(facade) {}
    CommandOutcome handle(const std::string& line) override;
    const char* name() const override { return "stats"; }
};

class SetLoggerHandler : public Handler {
public:
    explicit SetLoggerHandler(GameFacade* facade) : Handler(facade) {}
    CommandOutcome handle(const std::string& line) override;
    const char* name() const override { return "set_logger"; }
};

class SetFormatHandler : public Handler {
public:
    explicit SetFormatHandler(GameFacade* facade) : Handler(facade) {}
    CommandOutcome handle(const std::string& line) override;
    const char* name() const override { return "set_format"; }
};
