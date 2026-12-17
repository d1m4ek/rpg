#include "Command.h"

#include "GameFacade.h"

// Все команды делегируют в прикладной фасад — бизнес-логики здесь нет.

bool CreateUnitCommand::execute(GameFacade& facade, std::string& message) {
    return facade.createUnit(type_, pos_, message);
}

bool MoveUnitCommand::execute(GameFacade& facade, std::string& message) {
    return facade.moveUnit(unitId_, pos_, message);
}

bool AttackCommand::execute(GameFacade& facade, std::string& message) {
    return facade.attack(attackerId_, targetId_, message);
}

bool CollectResourceCommand::execute(GameFacade& facade, std::string& message) {
    return facade.collectResource(unitId_, pos_, message);
}

bool HealCommand::execute(GameFacade& facade, std::string& message) {
    return facade.heal(unitId_, message);
}

bool BuildBuildingCommand::execute(GameFacade& facade, std::string& message) {
    return facade.buildBuilding(type_, pos_, message);
}

bool ResearchCommand::execute(GameFacade& facade, std::string& message) {
    return facade.research(upgrade_, message);
}

bool DistributeResourcesCommand::execute(GameFacade& facade, std::string& message) {
    return facade.distributeResources(amount_, buildingId_, message);
}

bool ProduceUnitCommand::execute(GameFacade& facade, std::string& message) {
    return facade.produceUnit(type_, buildingId_, message);
}

bool StatsCommand::execute(GameFacade& facade, std::string& message) {
    return facade.getStats(scope_, message);
}

bool SetLoggerCommand::execute(GameFacade& facade, std::string& message) {
    return facade.setLoggerCommand(type_, argument_, message);
}

bool SetFormatCommand::execute(GameFacade& facade, std::string& message) {
    return facade.setFormatCommand(format_, message);
}
