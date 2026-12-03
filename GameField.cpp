#include "GameField.h"
#include <utility>
#include <iostream>
#include <cstdlib>

GameField::GameField(int width, int height, std::size_t maxUnits)
    : width_(width), height_(height), maxUnits_(maxUnits),
    terrainMap_(width, height) // Инициализация карты
{
    if (width <= 0 || height <= 0)
        throw std::invalid_argument("Field dimensions must be positive");

    grid_ = std::vector<std::vector<Unit*>>(height_, std::vector<Unit*>(width_, nullptr));
}

// ---------- Правило пяти ----------
GameField::GameField(const GameField& other)
    : width_(other.width_), height_(other.height_), maxUnits_(other.maxUnits_),
    terrainMap_(other.terrainMap_),
    grid_(other.height_, std::vector<Unit*>(other.width_, nullptr)) {
    units_.reserve(other.units_.size());
    for (const auto& up : other.units_) {
        units_.push_back(up->clone());
    }
    rebuildGrid();
}

GameField& GameField::operator=(const GameField& other) {
    if (this != &other) {
        GameField tmp(other);
        std::swap(width_, tmp.width_);
        std::swap(height_, tmp.height_);
        std::swap(maxUnits_, tmp.maxUnits_);
        std::swap(terrainMap_, tmp.terrainMap_);
        std::swap(units_, tmp.units_);
        std::swap(grid_, tmp.grid_);
    }
    return *this;
}

GameField::GameField(GameField&& other) noexcept
    : width_(other.width_), height_(other.height_), maxUnits_(other.maxUnits_),
    terrainMap_(std::move(other.terrainMap_)),
    units_(std::move(other.units_)), grid_(std::move(other.grid_)) {
    other.width_ = 0;
    other.height_ = 0;
    other.maxUnits_ = 0;
}

GameField& GameField::operator=(GameField&& other) noexcept {
    if (this != &other) {
        width_ = other.width_;
        height_ = other.height_;
        maxUnits_ = other.maxUnits_;
        terrainMap_ = std::move(other.terrainMap_);
        units_ = std::move(other.units_);
        grid_ = std::move(other.grid_);
        other.width_ = 0;
        other.height_ = 0;
        other.maxUnits_ = 0;
    }
    return *this;
}

GameField::~GameField() = default;

// ---------- Логика поля ----------
bool GameField::inBounds(Position p) const {
    return p.x >= 0 && p.x < width_ && p.y >= 0 && p.y < height_;
}

void GameField::rebuildGrid() {
    for (auto& row : grid_)
        for (auto& cell : row) cell = nullptr;
    for (const auto& up : units_) {
        Position p = up->position();
        grid_[p.y][p.x] = up.get();
    }
}

void GameField::addUnit(std::unique_ptr<Unit> unit) {
    if (!unit) throw std::invalid_argument("null unit");
    if (units_.size() >= maxUnits_)
        throw std::runtime_error("Field is full");
    Position p = unit->position();
    if (!inBounds(p))
        throw std::out_of_range("Unit position out of field");
    if (grid_[p.y][p.x] != nullptr)
        throw std::runtime_error("Cell is already occupied");

    grid_[p.y][p.x] = unit.get();
    units_.push_back(std::move(unit));
}

void GameField::removeUnitAt(Position pos) {
    if (!inBounds(pos)) throw std::out_of_range("Position out of field");
    Unit* target = grid_[pos.y][pos.x];
    if (!target) throw std::runtime_error("No unit at position");

    for (auto it = units_.begin(); it != units_.end(); ++it) {
        if (it->get() == target) {
            units_.erase(it);
            grid_[pos.y][pos.x] = nullptr;
            return;
        }
    }
}

void GameField::removeUnitAt(std::size_t index) {
    if (index >= units_.size()) throw std::out_of_range("Index out of range");
    Position p = units_[index]->position();
    units_.erase(units_.begin() + static_cast<std::ptrdiff_t>(index));
    grid_[p.y][p.x] = nullptr;
}

Unit* GameField::unitAt(Position pos) const {
    if (!inBounds(pos)) throw std::out_of_range("Position out of field");
    return grid_[pos.y][pos.x];
}

Unit* GameField::unitAt(std::size_t index) const {
    if (index >= units_.size()) throw std::out_of_range("Index out of range");
    return units_[index].get();
}

void GameField::moveUnit(Unit* unit, Position newPos) {
    if (!unit) throw std::invalid_argument("null unit");
    if (!inBounds(newPos)) throw std::out_of_range("New position out of field");
    if (grid_[newPos.y][newPos.x] != nullptr)
        throw std::runtime_error("Target cell is occupied");

    Terrain* terrain = terrainMap_.getTerrain(newPos.x, newPos.y);
    if (!terrain->isPassable()) {
        throw std::runtime_error("Terrain is not passable!");
    }

    Position oldPos = unit->position();
    grid_[oldPos.y][oldPos.x] = nullptr;
    grid_[newPos.y][newPos.x] = unit;
    unit->setPosition(newPos);
}

void GameField::draw(std::ostream& os) const {
    os << "X ";
    for (int x = 0; x < width_; ++x) os << "X ";
    os << "X\n";

    for (int y = 0; y < height_; ++y) {
        os << "X ";
        for (int x = 0; x < width_; ++x) {
            Unit* u = grid_[y][x];
            NeutralObject* obj = terrainMap_.getObject(x, y); // <--- Берем объект

            if (u != nullptr) {
                os << u->symbol() << " ";
            }
            else if (obj != nullptr) {
                os << obj->getSymbol() << " "; // Если нет юнита, но есть объект
            }
            else {
                os << terrainMap_.getTerrain(x, y)->getSymbol() << " ";
            }
        }
        os << "X\n";
    }

    os << "X ";
    for (int x = 0; x < width_; ++x) os << "X ";
    os << "X\n";
}

void GameField::generateRandomTerrain() {
    for (int y = 0; y < height_; ++y) {
        for (int x = 0; x < width_; ++x) {
            int r = rand() % 10;
            if (r < 6) {
                terrainMap_.setTerrain(x, y, std::make_shared<Plain>());
            }
            else if (r < 8) {
                terrainMap_.setTerrain(x, y, std::make_shared<Forest>());
            }
            else {
                terrainMap_.setTerrain(x, y, std::make_shared<Swamp>());
            }
        }
    }
}

void GameField::interactWithObject(Unit* unit, Position pos) {
    if (!unit) return;
    NeutralObject* obj = terrainMap_.getObject(pos.x, pos.y);
    if (obj) {
        obj->interact(*unit);
    }
    else {
        std::cout << "[Field] На этой клетке нет объекта.\n";
    }
}

void GameField::placeObject(int x, int y, std::shared_ptr<NeutralObject> obj) {
    terrainMap_.setObject(x, y, std::move(obj));
}

void GameField::placeTerrain(int x, int y, std::shared_ptr<Terrain> terrain) {
    terrainMap_.setTerrain(x, y, std::move(terrain));
}

void GameField::cleanupDeadUnits() {
    for (auto it = units_.begin(); it != units_.end(); ) {
        if (!(*it)->isAlive()) {
            // Находим позицию мертвого юнита и очищаем клетку
            Position p = (*it)->position();
            grid_[p.y][p.x] = nullptr;

            // Удаляем из вектора (it автоматически укажет на следующий элемент)
            it = units_.erase(it);
        }
        else {
            ++it; // Юнит жив, идем дальше
        }
    }
}