#pragma once

#include <array>
#include <memory>
#include <string>

#include "CameraComponent.h"
#include "CollisionComponent.h"
#include "ECSEngine.h"
#include "GameComponents.h"
#include "LocationComponent.h"
#include "ParticleComponent.h"
#include "SpriteComponent.h"
#include "TextComponent.h"

namespace Starhopper {
#define STARHOPPER_COMPONENTS                                                                     \
    ECSEngine::LocationComponent, ECSEngine::MovementComponent, ECSEngine::GravityComponent,      \
        ECSEngine::CollisionComponent, ECSEngine::TileMapComponent, ECSEngine::SpriteComponent,   \
        ECSEngine::TextComponent, ECSEngine::CameraComponent, ECSEngine::ParticleComponent,       \
        ECSEngine::EmitterComponent, Starhopper::PlayerComponent, Starhopper::EnemyComponent,     \
        Starhopper::PickupComponent, Starhopper::HazardComponent, Starhopper::SpringComponent,    \
        Starhopper::CheckpointComponent, Starhopper::DoorComponent, Starhopper::LockComponent,    \
        Starhopper::BobComponent, Starhopper::LightComponent, Starhopper::SignComponent,          \
        Starhopper::FadeComponent, Starhopper::MenuComponent

using Engine = ECSEngine::ECSEngine<STARHOPPER_COMPONENTS>;
using EngineView = ECSEngine::EngineView<STARHOPPER_COMPONENTS>;
using Scene = ECSEngine::SceneView<STARHOPPER_COMPONENTS>;
using ScenePtr = std::shared_ptr<Scene>;
using Entities = ECSEngine::EntityManager<STARHOPPER_COMPONENTS>;
using System = ECSEngine::System<STARHOPPER_COMPONENTS>;

using ECSEngine::CameraComponent;
using ECSEngine::CollisionComponent;
using ECSEngine::EmitterComponent;
using ECSEngine::GravityComponent;
using ECSEngine::LocationComponent;
using ECSEngine::MovementComponent;
using ECSEngine::ParticleComponent;
using ECSEngine::ParticleParams;
using ECSEngine::SpriteComponent;
using ECSEngine::TextAlign;
using ECSEngine::TextComponent;
using ECSEngine::TileMapComponent;
using ECSEngine::TileType;
using ECSEngine::tSystemReturn;
using ECSEngine::kContinue;
using ECSEngine::kExit;

constexpr unsigned int kWindowWidth = 1280;
constexpr unsigned int kWindowHeight = 720;
constexpr float kTileSize = 64.f;
constexpr int kLevelCount = 3;

namespace Layer {
constexpr int kSky = -100;
constexpr int kFar = -90;
constexpr int kMid = -80;
constexpr int kNear = -70;
constexpr int kDecorBack = -5;
constexpr int kTiles = 0;
constexpr int kLiquid = 5;
constexpr int kObjects = 10;
constexpr int kPickups = 15;
constexpr int kEnemies = 20;
constexpr int kPlayer = 30;
constexpr int kParticles = 40;
constexpr int kForeground = 50;
constexpr int kDarkness = 80;
constexpr int kGlow = 85;
constexpr int kHud = 100;
constexpr int kHudTop = 110;
}

struct LevelResult {
    bool completed = false;
    int gems = 0, totalGems = 0;
    int stars = 0, totalStars = 0;
    int score = 0;
    float time = 0.f;
};

struct GameSession {
    int level = 0;
    int score = 0;
    int scoreAtLevelStart = 0;
    int deaths = 0;
    std::array<LevelResult, kLevelCount> results;

    void Reset() { *this = GameSession(); }
    int TotalStars() const {
        int n = 0;
        for (const LevelResult& r : results) n += r.stars;
        return n;
    }
    float TotalTime() const {
        float t = 0;
        for (const LevelResult& r : results) t += r.time;
        return t;
    }
};
}
