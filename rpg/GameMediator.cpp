#include "GameMediator.h"

#include <sstream>

namespace {
constexpr int kBarracksCost = 200;
constexpr int kUnitProductionCost = 60;
constexpr int kResearchBaseCost = 100;
constexpr int kMaxResearchLevel = 3;
constexpr int kHealAmount = 25;

std::string positionText(Position p) {
    return "(" + std::to_string(p.x) + "," + std::to_string(p.y) + ")";
}
} // namespace

GameMediator::GameMediator(GameField& field, Base& base) : field_(field), base_(base) {
}

void GameMediator::setLogger(std::shared_ptr<ILogger> logger) {
    logger_ = std::move(logger);
    field_.setLogger(logger_);
    base_.setLogger(logger_);
}

const UnitFactory* GameMediator::resolveFactory(const std::string& type, bool& isLight) const {
    if (type == "swordsman") { isLight = true;  return &infantryFactory_; }
    if (type == "spearman") { isLight = false; return &infantryFactory_; }
    if (type == "lightarcher") { isLight = true;  return &archerFactory_; }
    if (type == "heavyarcher") { isLight = false; return &archerFactory_; }
    if (type == "cataphract") { isLight = true;  return &cavalryFactory_; }
    if (type == "horsearcher") { isLight = false; return &cavalryFactory_; }
    return nullptr;
}

Building* GameMediator::findBuilding(int id) const {
    for (const auto& building : buildings_) {
        if (building->id() == id) return building.get();
    }
    return nullptr;
}

int GameMediator::buildingIdAt(Position pos) const {
    for (const auto& building : buildings_) {
        if (building->position() == pos) return building->id();
    }
    return 0;
}

int GameMediator::researchLevel(const std::string& name) const {
    const auto it = research_.find(name);
    return it == research_.end() ? 0 : it->second;
}

bool GameMediator::findFreeCellNear(Position center, Position& out) const {
    for (int dy = -1; dy <= 1; ++dy) {
        for (int dx = -1; dx <= 1; ++dx) {
            if (dx == 0 && dy == 0) continue;
            const Position candidate{ center.x + dx, center.y + dy };
            if (candidate.x < 0 || candidate.y < 0 ||
                candidate.x >= field_.width() || candidate.y >= field_.height()) {
                continue;
            }
            if (field_.unitAt(candidate) != nullptr) continue;
            if (buildingIdAt(candidate) != 0) continue;
            const Terrain* terrain = field_.terrainAt(candidate);
            if (!terrain || !terrain->isPassable()) continue;
            out = candidate;
            return true;
        }
    }
    return false;
}

// ---------- Сценарии ----------
bool GameMediator::createUnit(const std::string& type, Position pos, std::string& message) {
    bool isLight = true;
    const UnitFactory* factory = resolveFactory(type, isLight);
    if (!factory) {
        message = "Неизвестный тип юнита '" + type +
                  "'. Доступно: swordsman, spearman, lightarcher, heavyarcher, cataphract, horsearcher";
        return false;
    }

    std::string reason;
    if (const int occupiedBy = buildingIdAt(pos); occupiedBy != 0) {
        message = "Клетка " + positionText(pos) + " занята зданием #" + std::to_string(occupiedBy);
        return false;
    }
    if (!base_.createUnit(*factory, isLight, pos, &reason)) {
        message = reason;
        return false;
    }
    message = reason; // "Создан юнит #N ..."
    return true;
}

bool GameMediator::moveUnit(int unitId, Position pos, std::string& message) {
    Unit* unit = field_.findById(unitId);
    if (!unit) {
        message = "Юнит #" + std::to_string(unitId) + " не найден";
        return false;
    }

    std::string reason;
    const Position from = unit->position();
    if (const int occupiedBy = buildingIdAt(pos); occupiedBy != 0) {
        message = "Клетка " + positionText(pos) + " занята зданием #" + std::to_string(occupiedBy) +
                  "; позиция осталась " + positionText(from);
        return false;
    }
    if (!field_.tryMoveUnit(*unit, pos, &reason)) {
        message = reason + "; позиция осталась " + positionText(from);
        return false;
    }
    message = "Юнит #" + std::to_string(unitId) + " перемещён " + positionText(from) +
              " -> " + positionText(pos);
    return true;
}

bool GameMediator::attack(int attackerId, int targetId, std::string& message) {
    if (attackerId == targetId) {
        message = "Юнит не может атаковать сам себя";
        return false;
    }
    Unit* attacker = field_.findById(attackerId);
    if (!attacker) {
        message = "Атакующий #" + std::to_string(attackerId) + " не найден";
        return false;
    }
    Unit* target = field_.findById(targetId);
    if (!target) {
        message = "Цель #" + std::to_string(targetId) + " не найдена";
        return false;
    }
    if (!attacker->isAlive()) {
        message = "Атакующий #" + std::to_string(attackerId) + " уже погиб";
        return false;
    }
    if (!target->isAlive()) {
        message = "Цель #" + std::to_string(targetId) + " уже погибла";
        return false;
    }

    const int bonus = researchLevel("attack_upgrade");
    const int damage = field_.attack(*attacker, *target, bonus);

    std::ostringstream os;
    os << "Юнит #" << attackerId << " нанёс " << damage << " урона юниту #" << targetId
       << " (HP: " << target->healthValue() << "/" << target->maxHealth() << ")";
    if (!target->isAlive()) os << " — цель погибла, лимит освобождён";
    message = os.str();
    return true;
}

bool GameMediator::collectResource(int unitId, Position pos, std::string& message) {
    Unit* unit = field_.findById(unitId);
    if (!unit) {
        message = "Юнит #" + std::to_string(unitId) + " не найден";
        return false;
    }
    if (!unit->isAlive()) {
        message = "Погибший юнит не может взаимодействовать";
        return false;
    }
    if (unit->position() != pos) {
        message = "Юнит #" + std::to_string(unitId) + " находится в " + positionText(unit->position()) +
                  ", а не в " + positionText(pos);
        return false;
    }

    NeutralObject* object = field_.objectAt(pos);
    if (!object) {
        message = "В клетке " + positionText(pos) + " нет нейтрального объекта";
        return false;
    }
    if (object->isUsed()) {
        message = "Объект " + object->name() + " уже использован";
        return false;
    }

    const int lootBefore = unit->loot();
    std::string reason;
    if (!field_.interactWithObject(*unit, pos, &reason)) {
        message = reason;
        return false;
    }
    message = "Юнит #" + std::to_string(unitId) + " взаимодействовал с " + object->name() +
              " в " + positionText(pos) + ", ресурсов собрано: " +
              std::to_string(unit->loot() - lootBefore) + ", у базы: " +
              std::to_string(base_.resources());
    return true;
}

bool GameMediator::heal(int unitId, std::string& message) {
    Unit* unit = field_.findById(unitId);
    if (!unit) {
        message = "Юнит #" + std::to_string(unitId) + " не найден";
        return false;
    }
    if (!unit->isAlive()) {
        message = "Погибшего юнита #" + std::to_string(unitId) + " нельзя лечить";
        return false;
    }
    const int healed = unit->heal(kHealAmount);
    if (healed == 0) {
        message = "У юнита #" + std::to_string(unitId) + " уже полное здоровье (" +
                  std::to_string(unit->healthValue()) + "/" + std::to_string(unit->maxHealth()) + ")";
        return false;
    }
    message = "Юнит #" + std::to_string(unitId) + " вылечен на " + std::to_string(healed) +
              " HP (текущее: " + std::to_string(unit->healthValue()) + "/" +
              std::to_string(unit->maxHealth()) + ")";
    return true;
}

bool GameMediator::buildBuilding(const std::string& type, Position pos, std::string& message) {
    if (type != "barracks") {
        message = "Неизвестный тип здания '" + type + "'. Доступно: barracks";
        return false;
    }
    if (pos.x < 0 || pos.y < 0 || pos.x >= field_.width() || pos.y >= field_.height()) {
        message = "Клетка " + positionText(pos) + " за границей поля " +
                  std::to_string(field_.width()) + "x" + std::to_string(field_.height());
        return false;
    }
    if (field_.unitAt(pos) != nullptr) {
        message = "Клетка " + positionText(pos) + " занята юнитом";
        return false;
    }
    if (const int existing = buildingIdAt(pos); existing != 0) {
        message = "Клетка " + positionText(pos) + " занята зданием #" + std::to_string(existing);
        return false;
    }
    if (field_.objectAt(pos) != nullptr) {
        message = "Клетка " + positionText(pos) + " занята нейтральным объектом";
        return false;
    }
    const Terrain* terrain = field_.terrainAt(pos);
    if (!terrain || !terrain->isPassable()) {
        message = "Ландшафт " + positionText(pos) + " не подходит для строительства";
        return false;
    }
    if (base_.resources() < kBarracksCost) {
        message = "Недостаточно ресурсов: нужно " + std::to_string(kBarracksCost) + ", есть " +
                  std::to_string(base_.resources());
        return false;
    }

    if (!base_.spendResources(kBarracksCost)) return false; // проверено выше, но учёт единый
    buildings_.push_back(std::make_unique<Barracks>(nextBuildingId_++, pos));
    logEvent("INFO", "BASE",
             "barracks #" + std::to_string(nextBuildingId_ - 1) + " built at " + positionText(pos));

    message = "Построено здание #" + std::to_string(nextBuildingId_ - 1) + " (barracks) в " +
              positionText(pos) + ", потрачено " + std::to_string(kBarracksCost) +
              ", осталось ресурсов: " + std::to_string(base_.resources());
    return true;
}

bool GameMediator::research(const std::string& upgrade, std::string& message) {
    if (upgrade != "attack_upgrade") {
        message = "Неизвестное исследование '" + upgrade + "'. Доступно: attack_upgrade";
        return false;
    }
    const int level = researchLevel(upgrade);
    if (level >= kMaxResearchLevel) {
        message = "Исследование " + upgrade + " уже максимального уровня (" +
                  std::to_string(kMaxResearchLevel) + ")";
        return false;
    }
    const int cost = kResearchBaseCost * (level + 1);
    if (base_.resources() < cost) {
        message = "Недостаточно ресурсов для исследования: нужно " + std::to_string(cost) +
                  ", есть " + std::to_string(base_.resources());
        return false;
    }
    if (!base_.spendResources(cost)) return false;

    research_[upgrade] = level + 1;
    logEvent("INFO", "BASE", "research '" + upgrade + "' completed, level " +
                                std::to_string(level + 1));
    message = "Исследование " + upgrade + " завершено: уровень " + std::to_string(level + 1) +
              ", +" + std::to_string(level + 1) + " к урону, потрачено " + std::to_string(cost) +
              ", осталось ресурсов: " + std::to_string(base_.resources());
    return true;
}

bool GameMediator::distributeResources(int amount, int buildingId, std::string& message) {
    Building* building = findBuilding(buildingId);
    if (!building) {
        message = "Здание #" + std::to_string(buildingId) + " не найдено";
        return false;
    }
    if (amount <= 0) {
        message = "Сумма должна быть положительной";
        return false;
    }
    if (base_.resources() < amount) {
        message = "Недостаточно ресурсов: нужно " + std::to_string(amount) + ", есть " +
                  std::to_string(base_.resources());
        return false;
    }
    if (!base_.spendResources(amount)) return false;

    building->addStock(amount);
    logEvent("INFO", "BASE", "resources " + std::to_string(amount) + " assigned to building #" +
                                std::to_string(buildingId));
    message = "Зданию #" + std::to_string(buildingId) + " передано " + std::to_string(amount) +
              " ресурсов (запас здания: " + std::to_string(building->stock()) +
              ", у базы осталось: " + std::to_string(base_.resources()) + ")";
    return true;
}

bool GameMediator::produceUnit(const std::string& type, int buildingId, std::string& message) {
    Building* building = findBuilding(buildingId);
    if (!building) {
        message = "Здание #" + std::to_string(buildingId) + " не найдено";
        return false;
    }
    if (!building->canProduce()) {
        message = "Здание #" + std::to_string(buildingId) + " (" + building->type() + ") не производит юнитов";
        return false;
    }

    bool isLight = true;
    const UnitFactory* factory = resolveFactory(type, isLight);
    if (!factory) {
        message = "Неизвестный тип юнита '" + type + "'";
        return false;
    }
    if (building->stock() < kUnitProductionCost) {
        message = "В здании #" + std::to_string(buildingId) + " недостаточно материалов: нужно " +
                  std::to_string(kUnitProductionCost) + ", есть " + std::to_string(building->stock()) +
                  ". Используйте distribute <сумма> to building " + std::to_string(buildingId);
        return false;
    }
    if (base_.currentUnits() >= base_.maxUnits()) {
        message = "Лимит юнитов базы исчерпан (" + std::to_string(base_.currentUnits()) + "/" +
                  std::to_string(base_.maxUnits()) + ")";
        return false;
    }

    Position cell;
    if (!findFreeCellNear(building->position(), cell)) {
        message = "Рядом со зданием #" + std::to_string(buildingId) + " нет свободной клетки";
        return false;
    }

    if (!building->takeStock(kUnitProductionCost)) return false; // проверено выше
    std::string reason;
    if (!base_.createUnit(*factory, isLight, cell, &reason)) {
        building->addStock(kUnitProductionCost); // возврат: частичного состояния нет
        message = reason;
        return false;
    }
    message = "Здание #" + std::to_string(buildingId) + " произвело юнита: " + reason +
              " (материалов в здании: " + std::to_string(building->stock()) + ")";
    logEvent("INFO", "BASE", "building #" + std::to_string(buildingId) + " produced " + type +
                                " (stock " + std::to_string(building->stock()) + ")");
    return true;
}

// ---------- Просмотр ----------
std::string GameMediator::statsText(const std::string& scope) const {
    const bool all = scope.empty();
    std::ostringstream os;

    if (all || scope == "resources") {
        int buildingStock = 0;
        for (const auto& building : buildings_) buildingStock += building->stock();
        os << "Ресурсы базы: " << base_.resources()
           << ", материалы зданий: " << buildingStock
           << ", всего: " << base_.resources() + buildingStock << "\n";
    }

    if (all || scope == "units") {
        os << "Юниты (" << field_.unitCount() << "/" << base_.maxUnits() << "):\n";
        if (field_.empty()) {
            os << "  нет\n";
        } else {
            for (const Unit& unit : field_) {
                os << "  ";
                unit.print(os);
                os << "\n";
            }
        }
    }

    if (all || scope == "buildings") {
        os << "Здания (" << buildings_.size() << "):\n";
        if (buildings_.empty()) {
            os << "  нет\n";
        } else {
            for (const auto& building : buildings_) {
                os << "  #" << building->id() << " " << building->type() << " в "
                   << positionText(building->position()) << ", HP " << building->hp() << "/"
                   << building->maxHp() << ", материалов: " << building->stock() << "\n";
            }
        }
    }

    if (all || scope == "research") {
        os << "Исследования:\n";
        if (research_.empty()) {
            os << "  нет\n";
        } else {
            for (const auto& entry : research_) {
                os << "  " << entry.first << ": уровень " << entry.second
                   << " (+" << entry.second << " к урону при атаке)\n";
            }
        }
    }

    // Показ статистики только читает состояние: исследование не применяется
    // повторно к значениям юнитов, поэтому повторный stats не меняет игру.
    return os.str();
}

bool GameMediator::getStats(const std::string& scope, std::string& message) const {
    if (!scope.empty() && scope != "units" && scope != "buildings" &&
        scope != "resources" && scope != "research") {
        message = "Неизвестный раздел статистики '" + scope +
                  "'. Доступно: stats, stats units, stats buildings, stats resources, stats research";
        return false;
    }
    message = statsText(scope);
    return true;
}

std::string GameMediator::helpText() const {
    std::ostringstream os;
    os << "Доступные команды:\n"
       << "  create <тип> at <x>,<y>            — создать юнита (типы: swordsman, spearman,\n"
       << "                                       lightarcher, heavyarcher, cataphract, horsearcher)\n"
       << "  move unit <id> to <x>,<y>          — переместить юнита\n"
       << "  attack unit <id> target <id>       — атаковать\n"
       << "  collect unit <id> from <x>,<y>     — взаимодействовать с объектом в клетке\n"
       << "  heal unit <id>                     — вылечить юнита на " << kHealAmount << " HP\n"
       << "  build <тип> at <x>,<y>             — построить здание (тип: barracks, " << kBarracksCost << " ресурсов)\n"
       << "  research <улучшение>               — исследовать (attack_upgrade, " << kResearchBaseCost << " ресурсов за уровень)\n"
       << "  distribute <сумма> to building <id>— передать ресурсы зданию\n"
       << "  produce <тип> in <id>              — произвести юнита в казармах (" << kUnitProductionCost << " материалов)\n"
       << "  stats [units|buildings|resources|research] — статистика\n"
       << "  set_logger <console|file <путь>|null> — выбрать получателя журнала\n"
       << "  set_format <text|json|csv>         — выбрать формат журнала\n"
       << "  help                               — эта справка\n"
       << "  quit                               — выход\n"
       << "Координаты: 0 <= x < " << field_.width() << ", 0 <= y < " << field_.height() << "\n";
    return os.str();
}
