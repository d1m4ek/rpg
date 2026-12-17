#pragma once
#include <cstddef>
#include <memory>
#include <ostream>
#include <string>
#include <vector>

#include "TerrainMap.h"
#include "Unit.h"

// Поле — единственный владелец юнитов (unique_ptr) и единственный источник
// истины о расположении: координата юнита и клетка сетки обновляются вместе.
// Изменяющие операции возвращают логический результат false при отказе,
// состояние при этом не меняется.
class GameField {
public:
    GameField(int width, int height, std::size_t maxUnits);

    // Правило пяти: глубокая копия клонирует юнитов (новые ID, без подписок).
    GameField(const GameField& other);
    GameField& operator=(const GameField& other);
    GameField(GameField&& other) noexcept;
    GameField& operator=(GameField&& other) noexcept;
    ~GameField() = default;

    int width() const { return width_; }
    int height() const { return height_; }
    std::size_t maxUnits() const { return maxUnits_; }
    std::size_t unitCount() const { return units_.size(); }
    bool empty() const { return units_.empty(); }
    void clear();

    // Журнал поля и всех его юнитов (nullptr — логирование выключено).
    void setLogger(std::shared_ptr<ILogger> logger);

    // Возвращают false и заполняют reason при отказе; прежнее состояние сохраняется.
    bool tryAddUnit(std::unique_ptr<Unit> unit, std::string* reason = nullptr);
    bool tryMoveUnit(Unit& unit, Position newPos, std::string* reason = nullptr);
    bool removeUnitById(int id);
    bool removeUnitAt(Position pos);
    bool interactWithObject(Unit& unit, Position pos, std::string* reason = nullptr);

    Unit* unitAt(Position pos) const;
    Unit* unitAt(std::size_t index) const;
    Unit* findById(int id) const;

    // Атака с учётом бонуса защиты клетки цели; bonusFromResearch добавляет
    // к атаке эффект исследования, не меняя саму формулу урона.
    // Возвращает нанесённый урон.
    int attack(Unit& attacker, Unit& target, int bonusFromResearch = 0);

    // Конец хода: тикают временные баффы.
    void advanceTurn();

    // Убирает погибших с поля (освобождает клетку); учёт базы уже обновлён событием.
    void cleanupDeadUnits();

    void draw(std::ostream& os) const;

    void placeTerrain(int x, int y, std::shared_ptr<Terrain> terrain);
    void placeObject(int x, int y, std::shared_ptr<NeutralObject> object);
    const Terrain* terrainAt(Position pos) const;
    NeutralObject* objectAt(Position pos) const;

    // Обход только занятых клеток — по вектору владеющих юнитов.
    class Iterator {
        using BaseIt = std::vector<std::unique_ptr<Unit>>::iterator;
        BaseIt it_;
    public:
        explicit Iterator(BaseIt it) : it_(it) {}
        Unit& operator*() const { return **it_; }
        Unit* operator->() const { return it_->get(); }
        Iterator& operator++() { ++it_; return *this; }
        bool operator==(const Iterator& other) const { return it_ == other.it_; }
        bool operator!=(const Iterator& other) const { return it_ != other.it_; }
    };

    class ConstIterator {
        using BaseIt = std::vector<std::unique_ptr<Unit>>::const_iterator;
        BaseIt it_;
    public:
        explicit ConstIterator(BaseIt it) : it_(it) {}
        const Unit& operator*() const { return **it_; }
        const Unit* operator->() const { return it_->get(); }
        ConstIterator& operator++() { ++it_; return *this; }
        bool operator==(const ConstIterator& other) const { return it_ == other.it_; }
        bool operator!=(const ConstIterator& other) const { return it_ != other.it_; }
    };

    Iterator begin() { return Iterator(units_.begin()); }
    Iterator end() { return Iterator(units_.end()); }
    ConstIterator begin() const { return ConstIterator(units_.begin()); }
    ConstIterator end() const { return ConstIterator(units_.end()); }

private:
    bool inBounds(Position p) const;
    int reachOn(const Terrain& terrain, const Unit& unit) const;
    void releaseCell(const Unit& unit);
    void eraseUnit(std::size_t index);
    void logEvent(const std::string& level, const std::string& source, const std::string& message) const;

    int width_;
    int height_;
    std::size_t maxUnits_;
    std::vector<std::unique_ptr<Unit>> units_;      // владеет юнитами
    std::vector<std::vector<Unit*>> grid_;          // невладеющий индекс [y][x]
    TerrainMap terrainMap_;
    std::shared_ptr<ILogger> logger_;
};
