#pragma once

#include <cmath>
#include <cstdint>
#include <vector>

#include "Entity.h"
#include "MathUtil.h"

namespace ECSEngine {
struct CollisionComponent {
    CollisionComponent(Rect box = {}, bool isStatic = false) : box(box), isStatic(isStatic) {}

    Rect WorldBox(const Point2D& loc) const { return box.Offset(loc); }

    Rect box;
    bool isStatic = false;
    bool collidesWithTiles = true;
    bool reportContacts = false;
    bool enabled = true;

    bool onGround = false;
    bool onCeiling = false;
    bool onLeftWall = false;
    bool onRightWall = false;
    std::vector<EntityID> contacts;
};

enum class TileType : std::uint8_t { kEmpty, kSolid, kOneWay };

struct TileMapComponent {
    TileMapComponent() = default;
    TileMapComponent(int w, int h, float size, Point2D originPt = {})
        : width(w), height(h), tileSize(size), origin(originPt),
          tiles(static_cast<std::size_t>(w * h), TileType::kEmpty) {}

    TileType Get(int x, int y) const {
        if (x < 0 || x >= width) return TileType::kSolid;
        if (y < 0 || y >= height) return TileType::kEmpty;
        return tiles[static_cast<std::size_t>(y * width + x)];
    }
    void Set(int x, int y, TileType type) {
        if (x < 0 || x >= width || y < 0 || y >= height) return;
        tiles[static_cast<std::size_t>(y * width + x)] = type;
    }
    bool IsSolid(int x, int y) const { return Get(x, y) == TileType::kSolid; }
    bool IsStandable(int x, int y) const { return Get(x, y) != TileType::kEmpty; }

    int ToTileX(float worldX) const {
        return static_cast<int>(std::floor((worldX - origin.x) / tileSize));
    }
    int ToTileY(float worldY) const {
        return static_cast<int>(std::floor((worldY - origin.y) / tileSize));
    }
    float TileLeft(int x) const { return origin.x + static_cast<float>(x) * tileSize; }
    float TileTop(int y) const { return origin.y + static_cast<float>(y) * tileSize; }
    Rect GetWorldRect() const {
        return Rect(origin, static_cast<float>(width) * tileSize,
                    static_cast<float>(height) * tileSize);
    }

    int width = 0, height = 0;
    float tileSize = 64.f;
    Point2D origin;
    std::vector<TileType> tiles;
};
}
