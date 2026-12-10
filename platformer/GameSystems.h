#pragma once

#include <memory>
#include <string>
#include <vector>

#include "Assets.h"
#include "Game.h"
#include "Level.h"

namespace Starhopper {
class GameSystem : public System {
public:
    GameSystem(std::shared_ptr<GameContext> ctx, std::shared_ptr<LevelState> level)
        : mCtx(std::move(ctx)), mLevel(std::move(level)) {}

protected:
    std::shared_ptr<GameContext> mCtx;
    std::shared_ptr<LevelState> mLevel;
};

class GameFlowSystem : public GameSystem {
public:
    using GameSystem::GameSystem;
    const std::string& GetName() const override;
    tSystemReturn Run(EngineView* engine, Scene* scene) override;

private:
    bool mIntroShown = false;
};

class PlayerSystem : public GameSystem {
public:
    using GameSystem::GameSystem;
    const std::string& GetName() const override;
    tSystemReturn Run(EngineView* engine, Scene* scene) override;
};

class EnemySystem : public GameSystem {
public:
    using GameSystem::GameSystem;
    const std::string& GetName() const override;
    tSystemReturn Run(EngineView* engine, Scene* scene) override;
};

class InteractionSystem : public GameSystem {
public:
    using GameSystem::GameSystem;
    const std::string& GetName() const override;
    tSystemReturn Run(EngineView* engine, Scene* scene) override;

private:
    void Hurt(EngineView* engine, Scene* scene, EntityID player, float knockDirection);
    void LoseHeartAndRespawn(EngineView* engine, Scene* scene, EntityID player);
    void Collect(EngineView* engine, Scene* scene, EntityID player, EntityID pickup);
    void UnlockNear(EngineView* engine, Scene* scene, const Rect& playerBox);
    float mDoorHintCooldown = 0.f;
};

class EffectsSystem : public GameSystem {
public:
    using GameSystem::GameSystem;
    const std::string& GetName() const override;
    tSystemReturn Run(EngineView* engine, Scene* scene) override;
};

class LanternSystem : public GameSystem {
public:
    using GameSystem::GameSystem;
    const std::string& GetName() const override;
    tSystemReturn Run(EngineView* engine, Scene* scene) override;
};

class HudSystem : public GameSystem {
public:
    using GameSystem::GameSystem;
    const std::string& GetName() const override;
    bool RunsWhilePaused() const override { return true; }
    tSystemReturn Run(EngineView* engine, Scene* scene) override;

private:
    void Build(Scene* scene);
    bool mBuilt = false;
    std::vector<EntityID> mHearts, mStars;
    EntityID mGemText = kNullEntity, mScoreText = kNullEntity, mInfoText = kNullEntity;
    EntityID mKeyIcon = kNullEntity, mLanternBack = kNullEntity, mLanternFill = kNullEntity;
};

class MenuSystem : public System {
public:
    explicit MenuSystem(std::shared_ptr<GameContext> ctx) : mCtx(std::move(ctx)) {}
    const std::string& GetName() const override;
    tSystemReturn Run(EngineView* engine, Scene* scene) override;

private:
    std::shared_ptr<GameContext> mCtx;
};

namespace Effects {
void Dust(Entities& em, Point2D at, sf::Color color, int count);
void Sparkle(Entities& em, const Assets& assets, Point2D at, sf::Color color, int count);
void Puff(Entities& em, Point2D at, int count);
void Splash(Entities& em, Point2D at, sf::Color color);
void Popup(Entities& em, Point2D at, const std::string& text, sf::Color color);
}
}
