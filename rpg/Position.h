#pragma once

// Позиция на поле. Один источник истины о расположении юнита —
// поле (GameField) хранит юнита в клетке, а сам юнит хранит ту же позицию.
struct Position {
    int x = 0;
    int y = 0;

    bool operator==(const Position& other) const {
        return x == other.x && y == other.y;
    }
    bool operator!=(const Position& other) const {
        return !(*this == other);
    }
};
