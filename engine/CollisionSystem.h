#pragma once

#include <string>
#include <vector>

#include "CollisionComponent.h"
#include "EngineView.h"
#include "LocationComponent.h"
#include "Scene.h"
#include "SystemManager.h"

namespace ECSEngine {
template <typename... Components>
class CollisionSystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static std::string name("CollisionSystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>*, SceneView<Components...>* scene) override {
        auto& em = scene->GetEntityManager();
        TileMapComponent* map = em.template TryGetComponent<TileMapComponent>(
            em.template FindFirst<TileMapComponent>());

        em.template ForEach<LocationComponent, MovementComponent, CollisionComponent>(
            [&](EntityID, LocationComponent& loc, MovementComponent& move,
                CollisionComponent& col) {
                col.onGround = col.onCeiling = col.onLeftWall = col.onRightWall = false;
                if (!col.enabled || col.isStatic || !col.collidesWithTiles || !map) return;
                Resolve(*map, loc, move, col);
            });

        mColliders.clear();
        em.template ForEach<LocationComponent, CollisionComponent>(
            [&](EntityID id, LocationComponent& loc, CollisionComponent& col) {
                if (!col.enabled) return;
                if (col.reportContacts) col.contacts.clear();
                mColliders.push_back({id, &col, col.WorldBox(loc.loc)});
            });
        for (const Collider& a : mColliders) {
            if (!a.col->reportContacts || a.col->isStatic) continue;
            for (const Collider& b : mColliders) {
                if (a.id != b.id && a.box.Intersects(b.box)) a.col->contacts.push_back(b.id);
            }
        }
        return kContinue;
    }

private:
    struct Collider {
        EntityID id;
        CollisionComponent* col;
        Rect box;
    };

    static void Resolve(const TileMapComponent& map, LocationComponent& loc,
                        MovementComponent& move, CollisionComponent& col) {
        constexpr float kEps = 0.01f;
        const Rect& b = col.box;
        const Point2D delta = loc.loc - loc.prevLoc;
        Point2D pos = loc.prevLoc;

        pos.x += delta.x;
        if (delta.x != 0.f) {
            const Rect box = b.Offset(pos);
            const int ty0 = map.ToTileY(box.Top() + kEps);
            const int ty1 = map.ToTileY(box.Bottom() - kEps);
            if (delta.x > 0.f) {
                const int tx = map.ToTileX(box.Right() - kEps);
                for (int ty = ty0; ty <= ty1; ++ty) {
                    if (map.IsSolid(tx, ty)) {
                        pos.x = map.TileLeft(tx) - b.Right();
                        if (move.velocity.x > 0.f) move.velocity.x = 0.f;
                        col.onRightWall = true;
                        break;
                    }
                }
            } else {
                const int tx = map.ToTileX(box.Left() + kEps);
                for (int ty = ty0; ty <= ty1; ++ty) {
                    if (map.IsSolid(tx, ty)) {
                        pos.x = map.TileLeft(tx + 1) - b.Left();
                        if (move.velocity.x < 0.f) move.velocity.x = 0.f;
                        col.onLeftWall = true;
                        break;
                    }
                }
            }
        }

        pos.y += delta.y;
        {
            const Rect box = b.Offset(pos);
            const int tx0 = map.ToTileX(box.Left() + kEps);
            const int tx1 = map.ToTileX(box.Right() - kEps);
            if (delta.y >= 0.f) {
                const float prevBottom = loc.prevLoc.y + b.Bottom();
                const int ty = map.ToTileY(box.Bottom() - kEps);
                for (int tx = tx0; tx <= tx1; ++tx) {
                    const TileType t = map.Get(tx, ty);
                    const bool land = t == TileType::kSolid ||
                                      (t == TileType::kOneWay && prevBottom <= map.TileTop(ty) + kEps);
                    if (land) {
                        pos.y = map.TileTop(ty) - b.Bottom();
                        if (move.velocity.y > 0.f) move.velocity.y = 0.f;
                        col.onGround = true;
                        break;
                    }
                }
            } else {
                const int ty = map.ToTileY(box.Top() + kEps);
                for (int tx = tx0; tx <= tx1; ++tx) {
                    if (map.IsSolid(tx, ty)) {
                        pos.y = map.TileTop(ty + 1) - b.Top();
                        if (move.velocity.y < 0.f) move.velocity.y = 0.f;
                        col.onCeiling = true;
                        break;
                    }
                }
            }
        }
        loc.loc = pos;
    }

    std::vector<Collider> mColliders;
};
}
