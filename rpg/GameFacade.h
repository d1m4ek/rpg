#pragma once
#include <memory>
#include <string>
#include <vector>

#include "Command.h"
#include "GameMediator.h"
#include "Handlers.h"
#include "Logger.h"

// Facade: единый прикладной вход. Ничего не считает сам — делегирует
// медиатору, а тот — прежним подсистемам (поле, база, здание, юнит).
// processInput — точка, куда попадает строка пользователя: она уходит
// в цепочку обработчиков, которая создаёт команду и выполняет её здесь.
class GameFacade {
public:
    explicit GameFacade(GameMediator& mediator, std::shared_ptr<ILogger> logger = nullptr);
    ~GameFacade();

    GameFacade(const GameFacade&) = delete;
    GameFacade& operator=(const GameFacade&) = delete;

    bool createUnit(const std::string& type, Position pos, std::string& message);
    bool moveUnit(int unitId, Position pos, std::string& message);
    bool attack(int attackerId, int targetId, std::string& message);
    bool collectResource(int unitId, Position pos, std::string& message);
    bool heal(int unitId, std::string& message);
    bool buildBuilding(const std::string& type, Position pos, std::string& message);
    bool research(const std::string& upgrade, std::string& message);
    bool distributeResources(int amount, int buildingId, std::string& message);
    bool produceUnit(const std::string& type, int buildingId, std::string& message);
    bool getStats(const std::string& scope, std::string& message);

    // Обрабатывает одну строку ввода: эхо ввода, цепочка handlers,
    // выполнение команды, вывод результата.
    CommandOutcome processInput(const std::string& line);

    // Команды управления журналом (set_logger / set_format).
    bool setLoggerCommand(const std::string& type, const std::string& argument,
                          std::string& message);
    bool setFormatCommand(const std::string& format, std::string& message);

    // Подключение/замена журнала; прокси прокидывается в посредник, поле и базу.
    void setLogger(std::shared_ptr<ILogger> logger);
    std::shared_ptr<ILogger> logger() const { return logger_; }

    std::string helpText() const { return mediator_.helpText(); }

    GameMediator& mediator() { return mediator_; }

private:
    void buildChain();

    GameMediator& mediator_;
    std::vector<std::unique_ptr<Handler>> handlers_;
    Handler* head_ = nullptr;
    std::shared_ptr<ILogger> logger_;
};
