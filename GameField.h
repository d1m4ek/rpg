#pragma once
#include <vector>
#include <memory>
#include <cstddef>
#include <stdexcept>
#include "Unit.h"
#include "Position.h"
#include "TerrainMap.h"

class GameField {
public:
    GameField(int width, int height, std::size_t maxUnits);
    void draw(std::ostream& os) const;
    // Правило пяти
    GameField(const GameField& other);
    GameField& operator=(const GameField& other);
    GameField(GameField&& other) noexcept;
    GameField& operator=(GameField&& other) noexcept;
    ~GameField();

    int width() const { return width_; }
    int height() const { return height_; }
    std::size_t maxUnits() const { return maxUnits_; }
    std::size_t unitCount() const { return units_.size(); }

    void addUnit(std::unique_ptr<Unit> unit);
    void removeUnitAt(Position pos);
    void removeUnitAt(std::size_t index);
    Unit* unitAt(Position pos) const;
    Unit* unitAt(std::size_t index) const;
    void moveUnit(Unit* unit, Position newPos);

    void interactWithObject(Unit* unit, Position pos);
    void generateRandomTerrain();
    void placeObject(int x, int y, std::shared_ptr<NeutralObject> obj);
    void placeTerrain(int x, int y, std::shared_ptr<Terrain> terrain);
    void cleanupDeadUnits();
    // Итератор, совместимый с range-based for
    class Iterator {
        using BaseIt = std::vector<std::unique_ptr<Unit>>::iterator;
        BaseIt it_;
    public:
        explicit Iterator(BaseIt it) : it_(it) {}
        Unit& operator*() const { return **it_; }
        Unit* operator->() const { return it_->get(); }
        Iterator& operator++() { ++it_; return *this; }
        bool operator!=(const Iterator& other) const { return it_ != other.it_; }
        bool operator==(const Iterator& other) const { return it_ == other.it_; }
    };

    Iterator begin() { return Iterator(units_.begin()); }
    Iterator end() { return Iterator(units_.end()); }

private:
    int width_;
    int height_;
    std::size_t maxUnits_;
    std::vector<std::unique_ptr<Unit>> units_;          // владеет юнитами
    std::vector<std::vector<Unit*>> grid_;              // невладеющий индекс [y][x]
    TerrainMap terrainMap_;
    void rebuildGrid();
    bool inBounds(Position p) const;
};