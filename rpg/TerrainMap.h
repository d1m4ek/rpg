#pragma once
#include <memory>
#include <stdexcept>
#include <vector>

#include "NeutralObjects.h"
#include "Terrain.h"
#include "TerrainProxy.h"
#include "Terrains.h"

// Карта: ландшафт клетки и нейтральный объект в клетке.
// При копировании поля ландшафт переиспользуется (он неизменяемый),
// а нейтральные объекты клонируются, чтобы копия имела своё состояние
// (собранный сундук в копии не опустошает сундук оригинала).
class TerrainMap {
    int width_;
    int height_;
    std::vector<std::vector<std::shared_ptr<Terrain>>> grid_;
    std::vector<std::vector<std::shared_ptr<NeutralObject>>> objects_;

    void allocateObjects() {
        objects_.assign(height_, std::vector<std::shared_ptr<NeutralObject>>(width_));
    }

public:
    TerrainMap(int width, int height) : width_(width), height_(height) {
        grid_.resize(height_, std::vector<std::shared_ptr<Terrain>>(width_));
        const auto plain = std::make_shared<Plain>();
        for (int y = 0; y < height_; ++y) {
            for (int x = 0; x < width_; ++x) {
                grid_[y][x] = std::make_shared<TerrainProxy>(plain);
            }
        }
        allocateObjects();
    }

    TerrainMap(const TerrainMap& other)
        : width_(other.width_), height_(other.height_), grid_(other.grid_) {
        allocateObjects();
        for (int y = 0; y < height_; ++y) {
            for (int x = 0; x < width_; ++x) {
                if (other.objects_[y][x]) {
                    objects_[y][x] = other.objects_[y][x]->clone();
                }
            }
        }
    }

    TerrainMap& operator=(const TerrainMap& other) {
        if (this != &other) {
            TerrainMap tmp(other);
            std::swap(width_, tmp.width_);
            std::swap(height_, tmp.height_);
            std::swap(grid_, tmp.grid_);
            std::swap(objects_, tmp.objects_);
        }
        return *this;
    }

    TerrainMap(TerrainMap&&) noexcept = default;
    TerrainMap& operator=(TerrainMap&&) noexcept = default;
    ~TerrainMap() = default;

    int width() const { return width_; }
    int height() const { return height_; }

    bool inBounds(int x, int y) const {
        return x >= 0 && x < width_ && y >= 0 && y < height_;
    }

    void setTerrain(int x, int y, std::shared_ptr<Terrain> terrain) {
        if (!inBounds(x, y)) throw std::out_of_range("TerrainMap: terrain out of bounds");
        if (!terrain) throw std::invalid_argument("TerrainMap: null terrain");
        grid_[y][x] = std::make_shared<TerrainProxy>(std::move(terrain));
    }

    Terrain* getTerrain(int x, int y) const {
        if (!inBounds(x, y)) throw std::out_of_range("TerrainMap: terrain out of bounds");
        return grid_[y][x].get();
    }

    void setObject(int x, int y, std::shared_ptr<NeutralObject> object) {
        if (!inBounds(x, y)) throw std::out_of_range("TerrainMap: object out of bounds");
        objects_[y][x] = std::move(object);
    }

    NeutralObject* getObject(int x, int y) const {
        if (!inBounds(x, y)) return nullptr;
        return objects_[y][x].get();
    }
};
