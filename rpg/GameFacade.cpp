#include "GameFacade.h"

#include <algorithm>
#include <cctype>
#include <iostream>
#include <sstream>

#include "LoggingProxy.h"

namespace {
std::string toLower(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return text;
}
} // namespace

GameFacade::GameFacade(GameMediator& mediator, std::shared_ptr<ILogger> logger)
    : mediator_(mediator),
      logger_(logger ? std::move(logger) : std::make_shared<NullLogger>()) {
    buildChain();
    mediator_.setLogger(logger_);
}

GameFacade::~GameFacade() = default;

void GameFacade::setLogger(std::shared_ptr<ILogger> logger) {
    logger_ = logger ? std::move(logger) : std::make_shared<NullLogger>();
    mediator_.setLogger(logger_);
}

bool GameFacade::setLoggerCommand(const std::string& type, const std::string& argument,
                                  std::string& message) {
    LoggingProxy* proxy = dynamic_cast<LoggingProxy*>(logger_.get());
    if (!proxy) {
        message = "Логирование не подключено: журнал не является LoggingProxy";
        return false;
    }
    if (!proxy->setLoggerFromString(type, argument)) {
        message = "Не удалось переключить логгер: " + proxy->lastError();
        return false;
    }
    message = "Логгер: " + proxy->loggerName() + ", формат: " + proxy->formatterName();
    return true;
}

bool GameFacade::setFormatCommand(const std::string& format, std::string& message) {
    LoggingProxy* proxy = dynamic_cast<LoggingProxy*>(logger_.get());
    if (!proxy) {
        message = "Логирование не подключено: журнал не является LoggingProxy";
        return false;
    }
    if (!proxy->setFormatterFromString(format)) {
        message = "Не удалось переключить формат: " + proxy->lastError();
        return false;
    }
    message = "Формат: " + proxy->formatterName() + ", логгер: " + proxy->loggerName();
    return true;
}

void GameFacade::buildChain() {
    handlers_.push_back(std::make_unique<HelpHandler>(this));
    handlers_.push_back(std::make_unique<CreateHandler>(this));
    handlers_.push_back(std::make_unique<MoveHandler>(this));
    handlers_.push_back(std::make_unique<AttackHandler>(this));
    handlers_.push_back(std::make_unique<CollectHandler>(this));
    handlers_.push_back(std::make_unique<HealHandler>(this));
    handlers_.push_back(std::make_unique<BuildHandler>(this));
    handlers_.push_back(std::make_unique<ResearchHandler>(this));
    handlers_.push_back(std::make_unique<DistributeHandler>(this));
    handlers_.push_back(std::make_unique<ProduceHandler>(this));
    handlers_.push_back(std::make_unique<StatsHandler>(this));
    handlers_.push_back(std::make_unique<SetLoggerHandler>(this));
    handlers_.push_back(std::make_unique<SetFormatHandler>(this));

    for (std::size_t i = 1; i < handlers_.size(); ++i) {
        handlers_[i - 1]->setNext(handlers_[i].get());
    }
    head_ = handlers_.front().get();
}

// ---------- Прикладной вход: только делегирование ----------
bool GameFacade::createUnit(const std::string& type, Position pos, std::string& message) {
    return mediator_.createUnit(type, pos, message);
}

bool GameFacade::moveUnit(int unitId, Position pos, std::string& message) {
    return mediator_.moveUnit(unitId, pos, message);
}

bool GameFacade::attack(int attackerId, int targetId, std::string& message) {
    return mediator_.attack(attackerId, targetId, message);
}

bool GameFacade::collectResource(int unitId, Position pos, std::string& message) {
    return mediator_.collectResource(unitId, pos, message);
}

bool GameFacade::heal(int unitId, std::string& message) {
    return mediator_.heal(unitId, message);
}

bool GameFacade::buildBuilding(const std::string& type, Position pos, std::string& message) {
    return mediator_.buildBuilding(type, pos, message);
}

bool GameFacade::research(const std::string& upgrade, std::string& message) {
    return mediator_.research(upgrade, message);
}

bool GameFacade::distributeResources(int amount, int buildingId, std::string& message) {
    return mediator_.distributeResources(amount, buildingId, message);
}

bool GameFacade::produceUnit(const std::string& type, int buildingId, std::string& message) {
    return mediator_.produceUnit(type, buildingId, message);
}

bool GameFacade::getStats(const std::string& scope, std::string& message) {
    return mediator_.getStats(scope, message);
}

CommandOutcome GameFacade::processInput(const std::string& line) {
    std::istringstream stream(line);
    std::string first;
    stream >> first;
    if (first.empty()) {
        CommandOutcome empty;
        empty.handled = true;
        empty.ok = true;
        return empty;
    }

    std::cout << "> " << line << "\n";

    const std::string keyword = toLower(first);
    // Команды управления журналом сами не пишутся как пользовательские действия,
    // чтобы переключение логгера/формата не засоряло журнал.
    if (keyword != "set_logger" && keyword != "set_format" && logger_) {
        logger_->log(LogEvent("INFO", "USER", line));
    }

    CommandOutcome outcome = head_->handle(line);
    if (!outcome.handled) {
        std::cout << "  Ошибка: " << outcome.message << "\n";
        return outcome;
    }
    if (outcome.ok) {
        std::cout << "  " << outcome.message << "\n";
    } else {
        std::cout << "  Ошибка: " << outcome.message << "\n";
    }
    return outcome;
}
