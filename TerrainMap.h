#pragma once
#include <vector>
#include <memory>
#include <stdexcept>
#include "Terrain.h"
#include "Terrains.h"
#include "TerrainProxy.h"
#include "NeutralObjects.h"

class TerrainMap {
    int width_;
    int height_;
    std::vector<std::vector<std::shared_ptr<Terrain>>> grid_;
    std::vector<std::vector<std::shared_ptr<NeutralObject>>> objects_;

public:
    TerrainMap(int width, int height) : width_(width), height_(height) {
        grid_.resize(height_, std::vector<std::shared_ptr<Terrain>>(width_));
        auto defaultTerrain = std::make_shared<Plain>();
        for (int y = 0; y < height_; ++y) {
            for (int x = 0; x < width_; ++x) {
                grid_[y][x] = std::make_shared<TerrainProxy>(defaultTerrain);
            }
        }
        objects_.resize(height_, std::vector<std::shared_ptr<NeutralObject>>(width_));
    }

    void setTerrain(int x, int y, std::shared_ptr<Terrain> terrain) {
        if (x < 0 || x >= width_ || y < 0 || y >= height_)
            throw std::out_of_range("TerrainMap: out of bounds");
        grid_[y][x] = std::make_shared<TerrainProxy>(std::move(terrain));
    }

    Terrain* getTerrain(int x, int y) const {
        if (x < 0 || x >= width_ || y < 0 || y >= height_)
            throw std::out_of_range("TerrainMap: out of bounds");
        return grid_[y][x].get();
    }

    void setObject(int x, int y, std::shared_ptr<NeutralObject> obj) {
        objects_[y][x] = obj;
    }

    NeutralObject* getObject(int x, int y) const {
        if (x < 0 || x >= width_ || y < 0 || y >= height_) return nullptr;
        return objects_[y][x].get();
    }
};