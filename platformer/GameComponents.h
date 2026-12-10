#pragma once

#include <functional>
#include <string>
#include <vector>

#include "Entity.h"
#include "MathUtil.h"
#include "SpriteManager.h"

namespace Starhopper {
using ECSEngine::EntityID;
using ECSEngine::kNullEntity;
using ECSEngine::Clamp;
using ECSEngine::Distance;
using ECSEngine::Lerp;
using ECSEngine::Point2D;
using ECSEngine::Random;
using ECSEngine::Rect;
using ECSEngine::SpriteID;

struct PlayerComponent {
    int hearts = 3;
    int maxHearts = 3;
    float invulnerable = 0.f;
    float stunned = 0.f;
    float coyote = 0.f;
    float jumpBuffer = 0.f;
    bool jumpHeld = false;
    bool facingLeft = false;
    float stepTimer = 0.f;
    bool wasGrounded = false;
    float lastFallSpeed = 0.f;
    float respawnTimer = 0.f;
    bool dead = false;
    float deadTimer = 0.f;
    bool finished = false;
    float finishTimer = 0.f;
    bool hasKey = false;
    float lantern = 1.f;
    Point2D checkpoint;
};

enum class EnemyKind { kSlime, kSpikySlime, kSnail, kMouse, kFly, kBee, kFish, kSaw, kMovingSaw };

struct EnemyComponent {
    EnemyKind kind = EnemyKind::kSlime;
    float speed = 60.f;
    float direction = -1.f;
    Point2D origin;
    float range = 0.f;
    float timer = 0.f;
    bool stompable = true;
    bool dead = false;
    float deadTimer = 0.f;
    int score = 50;
    std::vector<SpriteID> moveFrames;
    SpriteID deadSprite = 0;
};

enum class PickupKind { kGem, kStar, kHeart, kKey, kGlowCrystal };

struct PickupComponent {
    PickupKind kind = PickupKind::kGem;
    int score = 10;
};

struct HazardComponent {
    bool lethal = false;
};

struct SpringComponent {
    float power = 1350.f;
    float compressed = 0.f;
    SpriteID upSprite = 0, downSprite = 0;
};

struct CheckpointComponent {
    bool active = false;
    bool torch = false;
    std::vector<SpriteID> activeFrames;
};

struct DoorComponent {
    bool open = false;
    EntityID topPart = kNullEntity;
    SpriteID openTop = 0, openBottom = 0;
};

struct LockComponent {
    int tileX = 0, tileY = 0;
};

struct BobComponent {
    float amplitude = 5.f;
    float speed = 3.f;
    float phase = 0.f;
    float baseY = 0.f;
};

struct LightComponent {
    float radius = 200.f;
    Point2D offset;
    float flicker = 0.f;
    bool active = true;
    EntityID glow = kNullEntity;
};

struct SignComponent {
    EntityID textEntity = kNullEntity;
    float range = 150.f;
};

struct FadeComponent {
    float time = 0.f;
    float duration = 1.f;
    float fadeStart = 0.5f;
    float rise = 0.f;
};

struct MenuComponent {
    std::vector<std::string> items;
    std::vector<EntityID> itemTexts;
    int selected = 0;
    std::function<void(int)> onSelect;
    std::function<void()> onBack;
    EntityID cursor = kNullEntity;
};
}
