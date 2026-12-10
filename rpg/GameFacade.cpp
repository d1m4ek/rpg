#include "GameFacade.h"

#include <iostream>
#include <sstream>

GameFacade::GameFacade(GameMediator& mediator) : mediator_(mediator) {
    buildChain();
}

GameFacade::~GameFacade() = default;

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
