#include "GameField.h"

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <utility>

namespace {
void setReason(std::string* reason, const std::string& message) {
    if (reason) *reason = message;
}
} // namespace

GameField::GameField(int width, int height, std::size_t maxUnits)
    : width_(width), height_(height), maxUnits_(maxUnits), terrainMap_(width, height) {
    if (width <= 0 || height <= 0)
        throw std::invalid_argument("Field dimensions must be positive");
    grid_.assign(height_, std::vector<Unit*>(width_, nullptr));
}

// ---------- Правило пяти ----------
GameField::GameField(const GameField& other)
    : width_(other.width_), height_(other.height_), maxUnits_(other.maxUnits_),
      terrainMap_(other.terrainMap_),
      grid_(other.height_, std::vector<Unit*>(other.width_, nullptr)),
      logger_(other.logger_) {
    units_.reserve(other.units_.size());
    for (const auto& unit : other.units_) {
        units_.push_back(unit->clone()); // новый ID, пустые подписки
        units_.back()->setLogger(logger_);
    }
    for (const auto& unit : units_) {
        grid_[unit->position().y][unit->position().x] = unit.get();
    }
}

GameField& GameField::operator=(const GameField& other) {
    if (this != &other) {
        GameField tmp(other);
        std::swap(width_, tmp.width_);
        std::swap(height_, tmp.height_);
        std::swap(maxUnits_, tmp.maxUnits_);
        std::swap(units_, tmp.units_);
        std::swap(grid_, tmp.grid_);
        std::swap(terrainMap_, tmp.terrainMap_);
        std::swap(logger_, tmp.logger_);
    }
    return *this;
}

GameField::GameField(GameField&& other) noexcept
    : width_(other.width_), height_(other.height_), maxUnits_(other.maxUnits_),
      units_(std::move(other.units_)), grid_(std::move(other.grid_)),
      terrainMap_(std::move(other.terrainMap_)), logger_(std::move(other.logger_)) {
    other.width_ = 0;
    other.height_ = 0;
    other.maxUnits_ = 0;
}

GameField& GameField::operator=(GameField&& other) noexcept {
    if (this != &other) {
        width_ = other.width_;
        height_ = other.height_;
        maxUnits_ = other.maxUnits_;
        units_ = std::move(other.units_);
        grid_ = std::move(other.grid_);
        terrainMap_ = std::move(other.terrainMap_);
        logger_ = std::move(other.logger_);
        other.width_ = 0;
        other.height_ = 0;
        other.maxUnits_ = 0;
        other.grid_.clear();
    }
    return *this;
}

// ---------- Служебное ----------
void GameField::logEvent(const std::string& level, const std::string& source,
                         const std::string& message) const {
    if (logger_) logger_->log(LogEvent(level, source, message));
}

void GameField::setLogger(std::shared_ptr<ILogger> logger) {
    logger_ = std::move(logger);
    for (auto& unit : units_) {
        unit->setLogger(logger_);
    }
}

bool GameField::inBounds(Position p) const {
    return p.x >= 0 && p.x < width_ && p.y >= 0 && p.y < height_;
}

int GameField::reachOn(const Terrain& terrain, const Unit& unit) const {
    const int reach = static_cast<int>(unit.moveRange() * terrain.getSpeedMultiplier());
    return reach < 1 ? 1 : reach; // даже самое медленное место проходится на 1 клетку
}

void GameField::releaseCell(const Unit& unit) {
    const Position p = unit.position();
    if (inBounds(p) && grid_[p.y][p.x] == &unit) {
        grid_[p.y][p.x] = nullptr;
    }
}

void GameField::eraseUnit(std::size_t index) {
    releaseCell(*units_[index]);
    units_.erase(units_.begin() + static_cast<std::ptrdiff_t>(index));
}

// ---------- Изменяющие операции ----------
bool GameField::tryAddUnit(std::unique_ptr<Unit> unit, std::string* reason) {
    if (!unit) {
        setReason(reason, "null unit");
        return false;
    }
    if (units_.size() >= maxUnits_) {
        setReason(reason, "unit limit reached (" + std::to_string(units_.size()) + "/" +
                          std::to_string(maxUnits_) + ")");
        return false;
    }

    const Position p = unit->position();
    if (!inBounds(p)) {
        setReason(reason, "position (" + std::to_string(p.x) + "," + std::to_string(p.y) +
                          ") is out of field");
        return false;
    }

    Unit* occupant = grid_[p.y][p.x];
    if (occupant && occupant->isAlive()) {
        setReason(reason, "cell is already occupied by unit #" + std::to_string(occupant->id()));
        return false;
    }

    const Terrain* terrain = terrainMap_.getTerrain(p.x, p.y);
    if (!terrain->canEnter(*unit)) {
        setReason(reason, std::string("terrain ") + terrain->name() + " rejects " +
                          unit->name() + " (" + unit->categoryName() + ")");
        return false;
    }

    // Мёртвый юнит не блокирует клетку: убираем его перед размещением.
    if (occupant) {
        for (std::size_t i = 0; i < units_.size(); ++i) {
            if (units_[i].get() == occupant) {
                eraseUnit(i);
                break;
            }
        }
    }

    Unit* raw = unit.get();
    raw->setLogger(logger_);
    grid_[p.y][p.x] = raw;
    units_.push_back(std::move(unit));
    raw->notify(UnitEvent(EventType::Created, raw->id()));
    return true;
}

bool GameField::tryMoveUnit(Unit& unit, Position newPos, std::string* reason) {
    const Position oldPos = unit.position();
    if (!inBounds(oldPos) || grid_[oldPos.y][oldPos.x] != &unit) {
        setReason(reason, "unit does not belong to this field");
        return false;
    }
    if (!inBounds(newPos)) {
        setReason(reason, "destination is out of field");
        return false;
    }
    if (newPos == oldPos) {
        setReason(reason, "unit is already at the destination");
        return false;
    }

    Unit* occupant = grid_[newPos.y][newPos.x];
    if (occupant && occupant != &unit && occupant->isAlive()) {
        setReason(reason, "destination is occupied by unit #" + std::to_string(occupant->id()));
        return false;
    }

    const Terrain* terrain = terrainMap_.getTerrain(newPos.x, newPos.y);
    if (!terrain->canEnter(unit)) {
        setReason(reason, std::string("terrain ") + terrain->name() + " is impassable for " +
                          unit.name() + " (" + unit.categoryName() + ")");
        return false;
    }

    const int distance = std::max(std::abs(newPos.x - oldPos.x), std::abs(newPos.y - oldPos.y));
    // Скорость ограничена и клеткой выхода, и клеткой входа: из болота/леса
    // далеко не уедешь.
    const Terrain* fromTerrain = terrainMap_.getTerrain(oldPos.x, oldPos.y);
    const int reach = std::min(reachOn(*fromTerrain, unit), reachOn(*terrain, unit));
    if (distance > reach) {
        setReason(reason, "too far for " + std::string(terrain->name()) + ": reach " +
                          std::to_string(reach) + ", distance " + std::to_string(distance));
        return false;
    }

    if (occupant) {
        for (std::size_t i = 0; i < units_.size(); ++i) {
            if (units_[i].get() == occupant) {
                eraseUnit(i);
                break;
            }
        }
    }

    grid_[oldPos.y][oldPos.x] = nullptr;
    grid_[newPos.y][newPos.x] = &unit;
    unit.setPosition(newPos);
    logEvent("INFO", "UNIT:" + unit.name(),
             "Unit " + unit.name() + " (ID=" + std::to_string(unit.id()) + ") moved to (" +
                 std::to_string(newPos.x) + "," + std::to_string(newPos.y) + ")");
    return true;
}

bool GameField::removeUnitById(int id) {
    for (std::size_t i = 0; i < units_.size(); ++i) {
        if (units_[i]->id() == id) {
            Unit* unit = units_[i].get();
            unit->notify(UnitEvent(EventType::Removed, unit->id()));
            eraseUnit(i);
            return true;
        }
    }
    return false;
}

bool GameField::removeUnitAt(Position pos) {
    if (!inBounds(pos)) return false;
    Unit* unit = grid_[pos.y][pos.x];
    if (!unit) return false;
    return removeUnitById(unit->id());
}

void GameField::clear() {
    units_.clear();
    for (auto& row : grid_) {
        std::fill(row.begin(), row.end(), nullptr);
    }
}

// ---------- Бой ----------
int GameField::attack(Unit& attacker, Unit& target, int bonusFromResearch) {
    if (!attacker.isAlive() || !target.isAlive()) return 0;

    int defenseBonus = 0;
    const Position targetPos = target.position();
    if (inBounds(targetPos)) {
        defenseBonus = terrainMap_.getTerrain(targetPos.x, targetPos.y)->getDefenseBonus();
    }
    const int damage = attacker.dealDamageTo(target, defenseBonus, bonusFromResearch);
    logEvent("INFO", "UNIT:" + attacker.name(),
             "Unit " + attacker.name() + " (ID=" + std::to_string(attacker.id()) + ") attacked " +
                 target.name() + " (ID=" + std::to_string(target.id()) + ")");
    return damage;
}

void GameField::advanceTurn() {
    for (auto& unit : units_) {
        unit->tickBuffs();
    }
}

void GameField::cleanupDeadUnits() {
    for (std::size_t i = 0; i < units_.size();) {
        if (units_[i]->isAlive()) {
            ++i;
        } else {
            eraseUnit(i); // cell освобождается, учёт базы уже обновлён событием Destroyed
        }
    }
}

// ---------- Доступ ----------
Unit* GameField::unitAt(Position pos) const {
    if (!inBounds(pos)) return nullptr;
    return grid_[pos.y][pos.x];
}

Unit* GameField::unitAt(std::size_t index) const {
    return index < units_.size() ? units_[index].get() : nullptr;
}

Unit* GameField::findById(int id) const {
    for (const auto& unit : units_) {
        if (unit->id() == id) return unit.get();
    }
    return nullptr;
}

bool GameField::interactWithObject(Unit& unit, Position pos, std::string* reason) {
    if (!inBounds(pos)) {
        setReason(reason, "position is out of field");
        return false;
    }
    if (unit.position() != pos) {
        setReason(reason, "unit is not on this cell");
        return false;
    }
    NeutralObject* object = terrainMap_.getObject(pos.x, pos.y);
    if (!object) {
        setReason(reason, "no neutral object at this cell");
        return false;
    }
    const bool applied = object->interact(unit);
    if (applied) {
        std::ostringstream os;
        os << "unit " << unit.name() << " (ID=" << unit.id()
           << ") activated object: " << *object;
        logEvent("INFO", "ENV", os.str());
    }
    return applied;
}

void GameField::placeTerrain(int x, int y, std::shared_ptr<Terrain> terrain) {
    const std::string terrainName = terrain ? terrain->name() : "none";
    terrainMap_.setTerrain(x, y, std::move(terrain));
    logEvent("INFO", "ENV", "terrain changed at (" + std::to_string(x) + "," +
                                std::to_string(y) + ") to " + terrainName);
}

void GameField::placeObject(int x, int y, std::shared_ptr<NeutralObject> object) {
    terrainMap_.setObject(x, y, std::move(object));
}

const Terrain* GameField::terrainAt(Position pos) const {
    if (!inBounds(pos)) return nullptr;
    return terrainMap_.getTerrain(pos.x, pos.y);
}

NeutralObject* GameField::objectAt(Position pos) const {
    if (!inBounds(pos)) return nullptr;
    return terrainMap_.getObject(pos.x, pos.y);
}

void GameField::draw(std::ostream& os) const {
    os << "   ";
    for (int x = 0; x < width_; ++x) os << (x % 10) << ' ';
    os << "\n";

    for (int y = 0; y < height_; ++y) {
        os << (y % 10) << ": ";
        for (int x = 0; x < width_; ++x) {
            const Unit* unit = grid_[y][x];
            if (unit && unit->isAlive()) {
                os << unit->symbol() << ' ';
            } else {
                NeutralObject* object = terrainMap_.getObject(x, y);
                if (object) {
                    os << object->getSymbol() << ' ';
                } else {
                    os << terrainMap_.getTerrain(x, y)->getSymbol() << ' ';
                }
            }
        }
        os << "\n";
    }
    os << "Легенда: S/P пехота, a/A стрелки, C/H конница, * равнина, ^ лес, ~ болото, M горы, "
          "$ сундук, ! ловушка, + источник, & алтарь\n";
}
