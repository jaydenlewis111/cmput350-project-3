#include "GameSystems.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <utility>

#include "Scenes.h"

namespace Starhopper {
using Key = sf::Keyboard::Key;

namespace {
constexpr float kRunSpeed = 400.f;
constexpr float kGroundAccel = 3200.f;
constexpr float kGroundDecel = 3600.f;
constexpr float kAirAccel = 2100.f;
constexpr float kAirDecel = 900.f;
constexpr float kJumpSpeed = 880.f;
constexpr float kJumpCut = 0.45f;
constexpr float kCoyoteTime = 0.1f;
constexpr float kJumpBufferTime = 0.12f;
constexpr float kStompBounce = 600.f;
constexpr float kStompBounceHeld = 820.f;
constexpr float kInvulnerableTime = 1.6f;
constexpr float kStunTime = 0.3f;
constexpr float kRespawnDelay = 0.9f;
constexpr float kLanternDuration = 80.f;

bool JumpDown(const ECSEngine::InputManager& in) {
    return in.IsAnyDown({Key::Space, Key::W, Key::Up, Key::Z});
}

bool IsFlyer(EnemyKind kind) { return kind == EnemyKind::kFly || kind == EnemyKind::kBee; }

std::string FormatTime(float seconds) {
    const int total = static_cast<int>(seconds);
    char buffer[16];
    std::snprintf(buffer, sizeof(buffer), "%d:%02d", total / 60, total % 60);
    return buffer;
}
}

namespace Effects {
void Dust(Entities& em, Point2D at, sf::Color color, int count) {
    ParticleParams p;
    p.minAngle = 190.f;
    p.maxAngle = 350.f;
    p.minSpeed = 40.f;
    p.maxSpeed = 130.f;
    p.gravity = 250.f;
    p.minLife = 0.25f;
    p.maxLife = 0.5f;
    p.startSize = 12.f;
    p.endSize = 3.f;
    p.startColor = color;
    p.endColor = sf::Color(color.r, color.g, color.b, 0);
    p.spawnJitter = Point2D(14.f, 2.f);
    p.layer = Layer::kParticles;
    ECSEngine::SpawnParticles(em, at, p, count);
}

void Sparkle(Entities& em, const Assets& assets, Point2D at, sf::Color color, int count) {
    ParticleParams p;
    p.sprite = assets.sparkle;
    p.minSpeed = 80.f;
    p.maxSpeed = 280.f;
    p.drag = 3.f;
    p.minLife = 0.35f;
    p.maxLife = 0.7f;
    p.startSize = 16.f;
    p.endSize = 2.f;
    p.spin = 400.f;
    p.startColor = color;
    p.endColor = sf::Color(255, 255, 255, 0);
    p.additive = true;
    p.layer = Layer::kGlow;
    ECSEngine::SpawnParticles(em, at, p, count);
}

void Puff(Entities& em, Point2D at, int count) {
    ParticleParams p;
    p.minSpeed = 20.f;
    p.maxSpeed = 90.f;
    p.drag = 2.f;
    p.minLife = 0.4f;
    p.maxLife = 0.7f;
    p.startSize = 18.f;
    p.endSize = 34.f;
    p.spin = 90.f;
    p.startColor = sf::Color(245, 245, 255, 210);
    p.endColor = sf::Color(245, 245, 255, 0);
    p.spawnJitter = Point2D(12.f, 8.f);
    p.layer = Layer::kParticles;
    ECSEngine::SpawnParticles(em, at, p, count);
}

void Splash(Entities& em, Point2D at, sf::Color color) {
    ParticleParams p;
    p.minAngle = 200.f;
    p.maxAngle = 340.f;
    p.minSpeed = 250.f;
    p.maxSpeed = 520.f;
    p.gravity = 1400.f;
    p.minLife = 0.5f;
    p.maxLife = 0.9f;
    p.startSize = 12.f;
    p.endSize = 4.f;
    p.startColor = color;
    p.endColor = sf::Color(color.r, color.g, color.b, 0);
    p.spawnJitter = Point2D(16.f, 4.f);
    p.layer = Layer::kParticles;
    ECSEngine::SpawnParticles(em, at, p, 22);
}

void Popup(Entities& em, Point2D at, const std::string& text, sf::Color color) {
    EntityID id = em.CreateEntity("popup");
    TextComponent tc(text, 24, at, TextAlign::kCenter);
    tc.screenSpace = false;
    tc.fill = color;
    tc.outline = sf::Color(30, 20, 50);
    tc.outlineThickness = 3.f;
    tc.layer = 5;
    em.AddComponent(id, tc);
    FadeComponent fade;
    fade.duration = 0.9f;
    fade.fadeStart = 0.4f;
    fade.rise = 60.f;
    em.AddComponent(id, fade);
}
}

const std::string& GameFlowSystem::GetName() const {
    static std::string name("GameFlowSystem");
    return name;
}

tSystemReturn GameFlowSystem::Run(EngineView* engine, Scene* scene) {
    Entities& em = scene->GetEntityManager();
    const PlayerComponent* player = em.TryGetComponent<PlayerComponent>(mLevel->player);
    const bool playing = player && !player->dead && !player->finished;

    if (!mIntroShown) {
        mIntroShown = true;
        const Point2D size = scene->GetWindowManager().GetSceneSize();
        EntityID title = em.CreateEntity("title-card");
        TextComponent tc("Level " + std::to_string(mLevel->index + 1) + ": " + mLevel->name, 54,
                         Point2D(size.x * 0.5f, size.y * 0.30f), TextAlign::kCenter);
        tc.outlineThickness = 5.f;
        tc.outline = sf::Color(40, 20, 70);
        tc.fill = sf::Color(255, 230, 120);
        tc.layer = 10;
        em.AddComponent(title, tc);
        FadeComponent fade;
        fade.duration = 3.5f;
        fade.fadeStart = 0.6f;
        em.AddComponent(title, fade);

        EntityID intro = em.CreateEntity("intro");
        TextComponent it(mLevel->intro, 26, Point2D(size.x * 0.5f, size.y * 0.30f + 72.f),
                         TextAlign::kCenter);
        it.outlineThickness = 3.f;
        it.outline = sf::Color(40, 20, 70);
        it.layer = 10;
        em.AddComponent(intro, it);
        em.AddComponent(intro, fade);
    }

    if (playing) mLevel->time += engine->GetDeltaTime();

    const ECSEngine::InputManager& input = engine->GetInputManager();
    if (playing && (input.WasAnyPressed({Key::Escape, Key::P}) || !engine->HasFocus())) {
        engine->AddScene(MakePauseScene(mCtx));
    }
    return kContinue;
}

const std::string& PlayerSystem::GetName() const {
    static std::string name("PlayerSystem");
    return name;
}

tSystemReturn PlayerSystem::Run(EngineView* engine, Scene* scene) {
    Entities& em = scene->GetEntityManager();
    const ECSEngine::InputManager& input = engine->GetInputManager();
    const float dt = engine->GetDeltaTime();
    const Assets& a = mCtx->assets;

    em.ForEach<PlayerComponent, LocationComponent, MovementComponent, CollisionComponent,
               SpriteComponent, GravityComponent>([&](EntityID, PlayerComponent& p,
                                                      LocationComponent& loc,
                                                      MovementComponent& move,
                                                      CollisionComponent& col,
                                                      SpriteComponent& sprite,
                                                      GravityComponent& gravity) {
        if (p.dead) {
            sprite.PlayAnimation({a.playerHit}, 1.f);
            return;
        }
        if (p.finished) {
            sprite.PlayAnimation({a.playerFront}, 1.f);
            move.velocity.x = 0.f;
            return;
        }
        if (p.respawnTimer > 0.f) return;

        const bool grounded = col.onGround;
        float dir = 0.f;
        if (input.IsAnyDown({Key::A, Key::Left})) dir -= 1.f;
        if (input.IsAnyDown({Key::D, Key::Right})) dir += 1.f;
        if (p.stunned > 0.f) {
            p.stunned -= dt;
            dir = 0.f;
        }

        float accel;
        if (dir != 0.f) {
            accel = grounded ? kGroundAccel : kAirAccel;
            if (grounded && move.velocity.x * dir < 0.f) accel *= 1.5f;
            p.facingLeft = dir < 0.f;
        } else {
            accel = grounded ? kGroundDecel : kAirDecel;
            if (p.stunned > 0.f) accel = kAirDecel * 0.5f;
        }
        move.velocity.x = ECSEngine::Approach(move.velocity.x, dir * kRunSpeed, accel * dt);

        p.coyote = grounded ? kCoyoteTime : p.coyote - dt;
        const bool jumpPressed = input.WasAnyPressed({Key::Space, Key::W, Key::Up, Key::Z});
        p.jumpBuffer = jumpPressed ? kJumpBufferTime : p.jumpBuffer - dt;
        if (p.jumpBuffer > 0.f && p.coyote > 0.f && p.stunned <= 0.f) {
            move.velocity.y = -kJumpSpeed;
            p.jumpBuffer = 0.f;
            p.coyote = 0.f;
            p.jumpHeld = true;
            engine->GetSoundManager().PlaySound("jump", 55.f, Random::Float(0.95f, 1.05f));
            Effects::Dust(em, loc.loc + Point2D(20.f, 60.f), mLevel->theme->dustColor, 6);
        }
        if (p.jumpHeld && !JumpDown(input) && move.velocity.y < 0.f) {
            move.velocity.y *= kJumpCut;
            p.jumpHeld = false;
        }
        if (move.velocity.y >= 0.f) p.jumpHeld = false;
        gravity.scale = move.velocity.y > 0.f ? 1.2f : 1.f;

        if (grounded && !p.wasGrounded && p.lastFallSpeed > 500.f) {
            Effects::Dust(em, loc.loc + Point2D(20.f, 60.f), mLevel->theme->dustColor, 8);
            engine->GetSoundManager().PlaySound("step", 40.f, 0.8f);
        }
        p.wasGrounded = grounded;
        p.lastFallSpeed = move.velocity.y;

        if (grounded && std::fabs(move.velocity.x) > 80.f) {
            p.stepTimer -= dt;
            if (p.stepTimer <= 0.f) {
                p.stepTimer = 0.3f;
                engine->GetSoundManager().PlaySound("step", 18.f, Random::Float(0.9f, 1.15f));
                Effects::Dust(em, loc.loc + Point2D(20.f, 60.f), mLevel->theme->dustColor, 2);
            }
        } else {
            p.stepTimer = 0.f;
        }

        if (p.stunned > 0.f) {
            sprite.PlayAnimation({a.playerHit}, 1.f);
        } else if (!grounded) {
            sprite.PlayAnimation({a.playerJump}, 1.f);
        } else if (std::fabs(move.velocity.x) > 30.f) {
            sprite.PlayAnimation(a.playerWalk, 0.12f);
        } else {
            sprite.PlayAnimation(a.playerIdle, 0.45f);
        }
        sprite.flipX = p.facingLeft;
    });
    return kContinue;
}

const std::string& EnemySystem::GetName() const {
    static std::string name("EnemySystem");
    return name;
}

tSystemReturn EnemySystem::Run(EngineView* engine, Scene* scene) {
    Entities& em = scene->GetEntityManager();
    const float dt = engine->GetDeltaTime();
    const TileMapComponent* map =
        em.TryGetComponent<TileMapComponent>(em.FindFirst<TileMapComponent>());

    em.ForEach<EnemyComponent, LocationComponent, SpriteComponent, CollisionComponent>(
        [&](EntityID id, EnemyComponent& e, LocationComponent& loc, SpriteComponent& sprite,
            CollisionComponent& col) {
            e.timer += dt;
            if (e.dead) {
                e.deadTimer += dt;
                if (IsFlyer(e.kind)) {
                    sprite.rotation += 200.f * dt;
                    if (e.deadTimer > 2.f) em.RemoveEntity(id);
                } else if (e.deadTimer > 0.6f) {
                    Effects::Puff(em, loc.loc + Point2D(32.f, 48.f), 6);
                    em.RemoveEntity(id);
                }
                return;
            }

            switch (e.kind) {
                case EnemyKind::kSlime:
                case EnemyKind::kSpikySlime:
                case EnemyKind::kSnail:
                case EnemyKind::kMouse: {
                    MovementComponent* move = em.TryGetComponent<MovementComponent>(id);
                    if (!move) break;
                    if (col.onLeftWall) {
                        e.direction = 1.f;
                    } else if (col.onRightWall) {
                        e.direction = -1.f;
                    } else if (col.onGround && map) {
                        const Rect box = col.WorldBox(loc.loc);
                        const float aheadX = e.direction > 0.f ? box.Right() + 2.f : box.Left() - 2.f;
                        if (!map->IsStandable(map->ToTileX(aheadX), map->ToTileY(box.Bottom() + 2.f))) {
                            e.direction = -e.direction;
                        }
                    }
                    move->velocity.x = e.direction * e.speed;
                    sprite.flipX = e.direction > 0.f;
                    break;
                }
                case EnemyKind::kFly: {
                    const float t = e.timer * e.speed;
                    loc.prevLoc = loc.loc;
                    loc.loc = e.origin + Point2D(std::sin(t) * e.range, std::sin(e.timer * 3.f) * 10.f);
                    sprite.flipX = std::cos(t) > 0.f;
                    break;
                }
                case EnemyKind::kBee: {
                    loc.prevLoc = loc.loc;
                    loc.loc = e.origin + Point2D(std::sin(e.timer * 1.3f) * 14.f,
                                                 std::sin(e.timer * e.speed) * e.range);
                    break;
                }
                case EnemyKind::kFish: {
                    MovementComponent* move = em.TryGetComponent<MovementComponent>(id);
                    GravityComponent* gravity = em.TryGetComponent<GravityComponent>(id);
                    if (!move || !gravity) break;
                    if (gravity->scale == 0.f) {
                        if (e.timer > e.range) {
                            move->velocity = Point2D(0.f, -1000.f);
                            gravity->scale = 1.f;
                            e.timer = 0.f;
                        }
                    } else {
                        sprite.flipY = move->velocity.y > 0.f;
                        if (move->velocity.y > 0.f && loc.loc.y >= e.origin.y) {
                            loc.Teleport(e.origin);
                            move->velocity = Point2D();
                            gravity->scale = 0.f;
                            sprite.flipY = false;
                            e.timer = 0.f;
                            e.range = Random::Float(1.0f, 2.4f);
                        }
                    }
                    break;
                }
                case EnemyKind::kSaw:
                    sprite.rotation += 360.f * dt;
                    break;
                case EnemyKind::kMovingSaw:
                    loc.prevLoc = loc.loc;
                    loc.loc = e.origin + Point2D(std::sin(e.timer * e.speed) * e.range, 0.f);
                    sprite.rotation += 420.f * dt;
                    break;
            }
        });
    return kContinue;
}

const std::string& InteractionSystem::GetName() const {
    static std::string name("InteractionSystem");
    return name;
}

void InteractionSystem::Hurt(EngineView* engine, Scene* scene, EntityID player, float knockDirection) {
    Entities& em = scene->GetEntityManager();
    PlayerComponent& p = em.GetComponent<PlayerComponent>(player);
    if (p.invulnerable > 0.f || p.dead || p.finished || p.respawnTimer > 0.f) return;

    MovementComponent& move = em.GetComponent<MovementComponent>(player);
    const Point2D center = em.GetComponent<LocationComponent>(player).loc + Point2D(20.f, 30.f);
    --p.hearts;
    ++mCtx->session.deaths;
    engine->GetSoundManager().PlaySound("hurt", 80.f);
    if (auto* cam = em.TryGetComponent<CameraComponent>(mLevel->camera)) cam->Shake(10.f, 0.35f);
    Effects::Sparkle(em, mCtx->assets, center, sf::Color(255, 90, 90), 10);

    if (p.hearts <= 0) {
        p.dead = true;
        p.deadTimer = 0.f;
        move.velocity = Point2D(0.f, -800.f);
        em.GetComponent<CollisionComponent>(player).enabled = false;
        if (auto* cam = em.TryGetComponent<CameraComponent>(mLevel->camera)) cam->target = kNullEntity;
        return;
    }
    p.invulnerable = kInvulnerableTime;
    p.stunned = kStunTime;
    move.velocity = Point2D(knockDirection * 380.f, -520.f);
}

void InteractionSystem::LoseHeartAndRespawn(EngineView* engine, Scene* scene, EntityID player) {
    Entities& em = scene->GetEntityManager();
    PlayerComponent& p = em.GetComponent<PlayerComponent>(player);
    if (p.respawnTimer > 0.f || p.dead || p.finished) return;

    const Point2D center = em.GetComponent<LocationComponent>(player).loc + Point2D(20.f, 30.f);
    const sf::Color splash = mLevel->theme->lava ? sf::Color(255, 140, 40) : sf::Color(90, 200, 255);
    Effects::Splash(em, center, splash);
    p.invulnerable = 0.f;
    Hurt(engine, scene, player, 0.f);
    if (p.dead) return;

    p.invulnerable = 0.f;
    p.stunned = 0.f;
    p.respawnTimer = kRespawnDelay;
    em.GetComponent<SpriteComponent>(player).visible = false;
    em.GetComponent<CollisionComponent>(player).enabled = false;
    em.GetComponent<MovementComponent>(player).velocity = Point2D();
    em.GetComponent<GravityComponent>(player).scale = 0.f;
}

void InteractionSystem::Collect(EngineView* engine, Scene* scene, EntityID player, EntityID pickup) {
    Entities& em = scene->GetEntityManager();
    PlayerComponent& p = em.GetComponent<PlayerComponent>(player);
    const PickupComponent& item = em.GetComponent<PickupComponent>(pickup);
    const Point2D at = em.GetComponent<LocationComponent>(pickup).loc + Point2D(32.f, 32.f);
    ECSEngine::SoundManager& sounds = engine->GetSoundManager();
    const Assets& a = mCtx->assets;
    GameSession& session = mCtx->session;

    switch (item.kind) {
        case PickupKind::kGem:
            ++mLevel->gems;
            session.score += item.score;
            sounds.PlaySound("gem", 45.f, Random::Float(1.0f, 1.2f));
            Effects::Sparkle(em, a, at, sf::Color(255, 230, 120), 8);
            Effects::Popup(em, at - Point2D(0.f, 30.f), "+" + std::to_string(item.score),
                           sf::Color(255, 240, 150));
            break;
        case PickupKind::kStar:
            ++mLevel->stars;
            session.score += item.score;
            sounds.PlaySound("gem", 70.f, 1.5f);
            Effects::Sparkle(em, a, at, sf::Color(140, 200, 255), 24);
            Effects::Popup(em, at - Point2D(0.f, 30.f), "STAR! +250", sf::Color(160, 220, 255));
            break;
        case PickupKind::kHeart:
            if (p.hearts < p.maxHearts) {
                ++p.hearts;
                Effects::Popup(em, at - Point2D(0.f, 30.f), "+1 heart", sf::Color(150, 255, 255));
            } else {
                session.score += 50;
                Effects::Popup(em, at - Point2D(0.f, 30.f), "+50", sf::Color(255, 240, 150));
            }
            sounds.PlaySound("gem", 60.f, 0.8f);
            Effects::Sparkle(em, a, at, sf::Color(120, 255, 255), 12);
            break;
        case PickupKind::kKey:
            p.hasKey = true;
            session.score += item.score;
            sounds.PlaySound("unlock", 45.f, 1.4f);
            Effects::Sparkle(em, a, at, sf::Color(255, 220, 90), 20);
            Effects::Popup(em, at - Point2D(0.f, 30.f), "Key found!", sf::Color(255, 220, 90));
            break;
        case PickupKind::kGlowCrystal:
            p.lantern = std::min(1.f, p.lantern + 0.45f);
            session.score += item.score;
            sounds.PlaySound("gem", 60.f, 0.7f);
            Effects::Sparkle(em, a, at, sf::Color(120, 230, 255), 16);
            Effects::Popup(em, at - Point2D(0.f, 30.f), "Lantern +", sf::Color(150, 230, 255));
            break;
    }
    if (const LightComponent* light = em.TryGetComponent<LightComponent>(pickup)) {
        em.RemoveEntity(light->glow);
    }
    em.RemoveEntity(pickup);
}

void InteractionSystem::UnlockNear(EngineView* engine, Scene* scene, const Rect& playerBox) {
    Entities& em = scene->GetEntityManager();
    TileMapComponent* map = em.TryGetComponent<TileMapComponent>(em.FindFirst<TileMapComponent>());
    if (!map) return;

    std::map<std::pair<int, int>, EntityID> locks;
    std::vector<std::pair<int, int>> frontier;
    const Rect reach = playerBox.Expanded(6.f);
    em.ForEach<LockComponent>([&](EntityID id, LockComponent& lock) {
        locks[{lock.tileX, lock.tileY}] = id;
        const Rect tile(map->TileLeft(lock.tileX), map->TileTop(lock.tileY), kTileSize, kTileSize);
        if (reach.Intersects(tile)) frontier.push_back({lock.tileX, lock.tileY});
    });
    if (frontier.empty()) return;

    int opened = 0;
    while (!frontier.empty()) {
        const auto cell = frontier.back();
        frontier.pop_back();
        auto it = locks.find(cell);
        if (it == locks.end()) continue;
        map->Set(cell.first, cell.second, TileType::kEmpty);
        const Point2D center(map->TileLeft(cell.first) + 32.f, map->TileTop(cell.second) + 32.f);
        Effects::Sparkle(em, mCtx->assets, center, sf::Color(255, 220, 120), 6);
        Effects::Puff(em, center, 3);
        em.RemoveEntity(it->second);
        locks.erase(it);
        ++opened;
        frontier.push_back({cell.first + 1, cell.second});
        frontier.push_back({cell.first - 1, cell.second});
        frontier.push_back({cell.first, cell.second + 1});
        frontier.push_back({cell.first, cell.second - 1});
    }
    if (opened > 0) {
        engine->GetSoundManager().PlaySound("unlock", 50.f, 1.0f);
        if (auto* cam = em.TryGetComponent<CameraComponent>(mLevel->camera)) cam->Shake(6.f, 0.25f);
    }
}

tSystemReturn InteractionSystem::Run(EngineView* engine, Scene* scene) {
    Entities& em = scene->GetEntityManager();
    const EntityID pid = mLevel->player;
    if (!em.HasComponents<PlayerComponent, LocationComponent, MovementComponent,
                          CollisionComponent, SpriteComponent, GravityComponent>(pid)) {
        return kContinue;
    }
    PlayerComponent& p = em.GetComponent<PlayerComponent>(pid);
    LocationComponent& loc = em.GetComponent<LocationComponent>(pid);
    MovementComponent& move = em.GetComponent<MovementComponent>(pid);
    CollisionComponent& col = em.GetComponent<CollisionComponent>(pid);
    SpriteComponent& sprite = em.GetComponent<SpriteComponent>(pid);
    GravityComponent& gravity = em.GetComponent<GravityComponent>(pid);
    const float dt = engine->GetDeltaTime();
    ECSEngine::SoundManager& sounds = engine->GetSoundManager();
    GameSession& session = mCtx->session;

    mDoorHintCooldown -= dt;
    p.invulnerable = std::max(0.f, p.invulnerable - dt);

    if (p.dead) {
        const float before = p.deadTimer;
        p.deadTimer += dt;
        if (before < 1.6f && p.deadTimer >= 1.6f) engine->AddScene(MakeGameOverScene(mCtx));
        return kContinue;
    }
    if (p.finished) {
        const float before = p.finishTimer;
        p.finishTimer += dt;
        sprite.color.a = static_cast<std::uint8_t>(255.f * std::max(0.f, 1.f - p.finishTimer));
        if (before < 1.1f && p.finishTimer >= 1.1f) {
            LevelResult& result = session.results[static_cast<std::size_t>(mLevel->index)];
            result.completed = true;
            result.gems = mLevel->gems;
            result.totalGems = mLevel->totalGems;
            result.stars = mLevel->stars;
            result.totalStars = mLevel->totalStars;
            result.time = mLevel->time;
            result.score = session.score - session.scoreAtLevelStart;
            engine->AddScene(MakeLevelCompleteScene(mCtx));
        }
        return kContinue;
    }
    if (p.respawnTimer > 0.f) {
        p.respawnTimer -= dt;
        if (p.respawnTimer <= 0.f) {
            loc.Teleport(p.checkpoint);
            move.velocity = Point2D();
            sprite.visible = true;
            col.enabled = true;
            gravity.scale = 1.f;
            p.invulnerable = 1.2f;
            p.lantern = std::max(p.lantern, 0.5f);
            if (auto* cam = em.TryGetComponent<CameraComponent>(mLevel->camera)) cam->snapNextFrame = true;
            Effects::Sparkle(em, mCtx->assets, loc.loc + Point2D(20.f, 30.f), sf::Color(180, 255, 200), 14);
        }
        return kContinue;
    }

    if (mCtx->debugKeys && engine->GetInputManager().WasPressed(sf::Keyboard::Key::F9)) {
        p.finished = true;
        p.finishTimer = 0.f;
        move.velocity = Point2D();
        return kContinue;
    }

    if (loc.loc.y > mLevel->worldRect.Bottom() + 64.f) {
        LoseHeartAndRespawn(engine, scene, pid);
        return kContinue;
    }

    const Rect box = col.WorldBox(loc.loc);
    const float prevBottom = loc.prevLoc.y + col.box.Bottom();
    for (EntityID other : col.contacts) {
        if (!em.IsAlive(other) || p.respawnTimer > 0.f || p.dead) continue;
        const LocationComponent* otherLoc = em.TryGetComponent<LocationComponent>(other);
        const CollisionComponent* otherCol = em.TryGetComponent<CollisionComponent>(other);
        if (!otherLoc || !otherCol) continue;
        const Rect otherBox = otherCol->WorldBox(otherLoc->loc);

        if (em.HasComponent<PickupComponent>(other)) {
            Collect(engine, scene, pid, other);
        } else if (EnemyComponent* enemy = em.TryGetComponent<EnemyComponent>(other)) {
            if (enemy->dead) continue;
            const bool stomp = enemy->stompable && move.velocity.y > 0.f &&
                               prevBottom <= otherBox.Top() + 16.f;
            if (stomp) {
                enemy->dead = true;
                em.GetComponent<CollisionComponent>(other).enabled = false;
                SpriteComponent& es = em.GetComponent<SpriteComponent>(other);
                es.StopAnimation();
                es.sprite = enemy->deadSprite;
                if (IsFlyer(enemy->kind)) {
                    es.flipY = true;
                    em.AddComponent(other, MovementComponent(Point2D(0.f, -150.f)));
                    em.AddComponent(other, GravityComponent());
                } else if (MovementComponent* em2 = em.TryGetComponent<MovementComponent>(other)) {
                    em2->velocity.x = 0.f;
                }
                session.score += enemy->score;
                Effects::Popup(em, otherBox.Center() - Point2D(0.f, 40.f),
                               "+" + std::to_string(enemy->score), sf::Color(255, 240, 150));
                Effects::Dust(em, Point2D(otherBox.Center().x, otherBox.Top()), sf::Color::White, 8);
                sounds.PlaySound("stomp", 70.f, 1.3f);
                const bool held = JumpDown(engine->GetInputManager());
                move.velocity.y = -(held ? kStompBounceHeld : kStompBounce);
                p.jumpHeld = held;
            } else {
                Hurt(engine, scene, pid, box.Center().x < otherBox.Center().x ? -1.f : 1.f);
            }
        } else if (const HazardComponent* hazard = em.TryGetComponent<HazardComponent>(other)) {
            if (hazard->lethal) {
                LoseHeartAndRespawn(engine, scene, pid);
            } else {
                Hurt(engine, scene, pid, box.Center().x < otherBox.Center().x ? -1.f : 1.f);
            }
        } else if (SpringComponent* spring = em.TryGetComponent<SpringComponent>(other)) {
            if (move.velocity.y >= 0.f && prevBottom <= otherBox.Top() + 24.f) {
                move.velocity.y = -spring->power;
                spring->compressed = 0.25f;
                p.jumpHeld = false;
                p.coyote = 0.f;
                sounds.PlaySound("spring", 70.f);
                Effects::Dust(em, Point2D(otherBox.Center().x, otherBox.Top()), sf::Color::White, 6);
            }
        } else if (CheckpointComponent* checkpoint = em.TryGetComponent<CheckpointComponent>(other)) {
            if (!checkpoint->active) {
                checkpoint->active = true;
                p.checkpoint = Point2D(otherLoc->loc.x + 12.f, otherLoc->loc.y + 4.f);
                if (checkpoint->torch) p.lantern = 1.f;
                if (LightComponent* light = em.TryGetComponent<LightComponent>(other)) light->active = true;
                sounds.PlaySound("checkpoint", 60.f, 0.75f);
                Effects::Sparkle(em, mCtx->assets, otherBox.Center(), sf::Color(255, 240, 140), 18);
                Effects::Popup(em, otherBox.Center() - Point2D(0.f, 60.f),
                               checkpoint->torch ? "Torch lit!" : "Checkpoint!",
                               sf::Color(255, 255, 255));
            }
        } else if (DoorComponent* door = em.TryGetComponent<DoorComponent>(other)) {
            if (!p.hasKey) {
                if (mDoorHintCooldown <= 0.f) {
                    Effects::Popup(em, otherBox.Center() - Point2D(0.f, 90.f), "Locked! Find the key",
                                   sf::Color(255, 200, 200));
                    sounds.PlaySound("hurt", 30.f, 1.5f);
                    mDoorHintCooldown = 2.f;
                }
            } else if (!door->open) {
                door->open = true;
                sounds.PlaySound("unlock", 60.f, 0.9f);
                Effects::Sparkle(em, mCtx->assets, otherBox.Center(), sf::Color(255, 255, 200), 20);
            } else if (col.onGround && std::fabs(box.Center().x - otherBox.Center().x) < 20.f) {
                p.finished = true;
                p.finishTimer = 0.f;
                move.velocity = Point2D();
                sounds.PlaySound("checkpoint", 80.f, 1.25f);
                Effects::Sparkle(em, mCtx->assets, otherBox.Center(), sf::Color(255, 240, 160), 30);
            }
        }
    }

    if (p.hasKey && !p.dead && p.respawnTimer <= 0.f) UnlockNear(engine, scene, box);
    return kContinue;
}

const std::string& EffectsSystem::GetName() const {
    static std::string name("EffectsSystem");
    return name;
}

tSystemReturn EffectsSystem::Run(EngineView* engine, Scene* scene) {
    Entities& em = scene->GetEntityManager();
    const float dt = engine->GetDeltaTime();

    em.ForEach<BobComponent, SpriteComponent>([dt](EntityID, BobComponent& bob, SpriteComponent& sprite) {
        bob.phase += bob.speed * dt;
        sprite.bounds.topLeft.y = bob.baseY + std::sin(bob.phase) * bob.amplitude;
    });

    em.ForEach<FadeComponent>([&](EntityID id, FadeComponent& fade) {
        fade.time += dt;
        if (fade.time >= fade.duration) {
            em.RemoveEntity(id);
            return;
        }
        const float t = fade.time / fade.duration;
        const float alpha = t < fade.fadeStart ? 1.f : 1.f - (t - fade.fadeStart) / (1.f - fade.fadeStart);
        const auto a8 = static_cast<std::uint8_t>(255.f * Clamp(alpha, 0.f, 1.f));
        if (TextComponent* text = em.TryGetComponent<TextComponent>(id)) {
            text->fill.a = a8;
            text->outline.a = a8;
            text->position.y -= fade.rise * dt;
        }
        if (SpriteComponent* sprite = em.TryGetComponent<SpriteComponent>(id)) sprite->color.a = a8;
    });

    em.ForEach<SpringComponent, SpriteComponent>([dt](EntityID, SpringComponent& spring, SpriteComponent& sprite) {
        spring.compressed = std::max(0.f, spring.compressed - dt);
        sprite.sprite = spring.compressed > 0.f ? spring.downSprite : spring.upSprite;
    });

    em.ForEach<CheckpointComponent, SpriteComponent>([](EntityID, CheckpointComponent& checkpoint, SpriteComponent& sprite) {
        if (checkpoint.active) sprite.PlayAnimation(checkpoint.activeFrames, 0.3f);
    });

    em.ForEach<DoorComponent, SpriteComponent>([&](EntityID, DoorComponent& door, SpriteComponent& sprite) {
        if (!door.open) return;
        sprite.sprite = door.openBottom;
        if (SpriteComponent* top = em.TryGetComponent<SpriteComponent>(door.topPart)) top->sprite = door.openTop;
    });

    const LocationComponent* playerLoc = em.TryGetComponent<LocationComponent>(mLevel->player);
    em.ForEach<SignComponent, LocationComponent>([&](EntityID, SignComponent& sign, LocationComponent& loc) {
        if (TextComponent* text = em.TryGetComponent<TextComponent>(sign.textEntity)) {
            text->visible = playerLoc && Distance(playerLoc->loc, loc.loc) < sign.range;
        }
    });
    if (PlayerComponent* p = em.TryGetComponent<PlayerComponent>(mLevel->player)) {
        if (SpriteComponent* sprite = em.TryGetComponent<SpriteComponent>(mLevel->player)) {
            sprite->shader = p->invulnerable > 0.f && !p->dead
                                 ? scene->GetShaderManager().GetShader("flash")
                                 : nullptr;
        }
    }
    return kContinue;
}

const std::string& LanternSystem::GetName() const {
    static std::string name("LanternSystem");
    return name;
}

tSystemReturn LanternSystem::Run(EngineView* engine, Scene* scene) {
    if (!mLevel->theme || !mLevel->theme->dark) return kContinue;
    Entities& em = scene->GetEntityManager();
    ECSEngine::WindowManager& wm = scene->GetWindowManager();
    const float dt = engine->GetDeltaTime();
    const float time = scene->GetTime();

    if (PlayerComponent* p = em.TryGetComponent<PlayerComponent>(mLevel->player)) {
        if (!p->dead && !p->finished) p->lantern = std::max(0.f, p->lantern - dt / kLanternDuration);
        if (LightComponent* light = em.TryGetComponent<LightComponent>(mLevel->player)) {
            light->radius = 130.f + 300.f * p->lantern;
            const bool visible = em.GetComponent<SpriteComponent>(mLevel->player).visible;
            light->active = visible || p->dead;
            if (SpriteComponent* glow = em.TryGetComponent<SpriteComponent>(light->glow)) {
                const float size = light->radius * 1.1f;
                glow->bounds = Rect(-size * 0.5f, -size * 0.5f, size, size);
            }
        }
    }

    struct Light {
        sf::Glsl::Vec3 value;
        float distance;
    };
    std::vector<Light> lights;
    const Point2D sceneSize = wm.GetSceneSize();
    const Point2D sceneCenter = sceneSize * 0.5f;
    const float scale = wm.GetWorldScale();
    em.ForEach<LightComponent, LocationComponent>([&](EntityID id, LightComponent& light, LocationComponent& loc) {
        const Point2D world = loc.loc + light.offset;
        if (SpriteComponent* glow = em.TryGetComponent<SpriteComponent>(light.glow)) {
            glow->visible = light.active;
            if (LocationComponent* glowLoc = em.TryGetComponent<LocationComponent>(light.glow)) {
                glowLoc->loc = world;
            }
        }
        if (!light.active) return;
        const Point2D pos = wm.WorldToScene(world);
        const float flicker = 1.f + light.flicker * std::sin(time * 11.f + static_cast<float>(ECSEngine::EntityIndex(id)) * 1.7f);
        const float radius = light.radius / scale * flicker;
        if (pos.x < -radius || pos.y < -radius || pos.x > sceneSize.x + radius ||
            pos.y > sceneSize.y + radius) {
            return;
        }
        lights.push_back({sf::Glsl::Vec3(pos.x, pos.y, radius), Distance(pos, sceneCenter)});
    });
    std::sort(lights.begin(), lights.end(),
              [](const Light& a, const Light& b) { return a.distance < b.distance; });
    constexpr std::size_t kMaxLights = 24;
    std::vector<sf::Glsl::Vec3> values;
    for (std::size_t i = 0; i < lights.size() && i < kMaxLights; ++i) values.push_back(lights[i].value);

    if (sf::Shader* shader = scene->GetShaderManager().GetShader("lantern")) {
        if (!values.empty()) shader->setUniformArray("uLights", values.data(), values.size());
        shader->setUniform("uLightCount", static_cast<int>(values.size()));
        shader->setUniform("uDarkness", 0.97f);
    }
    return kContinue;
}

const std::string& HudSystem::GetName() const {
    static std::string name("HudSystem");
    return name;
}

void HudSystem::Build(Scene* scene) {
    Entities& em = scene->GetEntityManager();
    const Assets& a = mCtx->assets;
    const Point2D size = scene->GetWindowManager().GetSceneSize();
    sf::Shader* shimmer = scene->GetShaderManager().GetShader("shimmer");
    auto icon = [&](SpriteID sprite, Rect rect) {
        EntityID id = em.CreateEntity("hud");
        em.AddComponent(id, SpriteComponent(sprite, rect, Layer::kHud));
        return id;
    };
    auto text = [&](Point2D pos, unsigned int sizePx, TextAlign align) {
        EntityID id = em.CreateEntity("hud-text");
        TextComponent tc("", sizePx, pos, align);
        tc.outlineThickness = 3.f;
        tc.outline = sf::Color(30, 20, 50);
        em.AddComponent(id, tc);
        return id;
    };

    EntityID strip = icon(a.white, Rect(0.f, 0.f, size.x, 64.f));
    em.GetComponent<SpriteComponent>(strip).color = sf::Color(10, 10, 30, 90);

    const PlayerComponent* p = em.TryGetComponent<PlayerComponent>(mLevel->player);
    const int maxHearts = p ? p->maxHearts : 3;
    for (int i = 0; i < maxHearts; ++i) {
        mHearts.push_back(icon(a.heartFull, Rect(12.f + static_cast<float>(i) * 48.f, 8.f, 48.f, 48.f)));
    }
    const std::size_t gemColor = mLevel->index == 0 ? 0 : (mLevel->index == 1 ? 2 : 3);
    icon(a.gems[gemColor], Rect(170.f, 10.f, 44.f, 44.f));
    mGemText = text(Point2D(216.f, 14.f), 28, TextAlign::kLeft);
    for (int i = 0; i < mLevel->totalStars; ++i) {
        mStars.push_back(icon(a.star, Rect(340.f + static_cast<float>(i) * 46.f, 8.f, 46.f, 46.f)));
        em.GetComponent<SpriteComponent>(mStars.back()).shader = shimmer;
    }
    mKeyIcon = icon(mLevel->theme->key, Rect(490.f, 6.f, 52.f, 52.f));
    mScoreText = text(Point2D(size.x - 16.f, 6.f), 30, TextAlign::kRight);
    mInfoText = text(Point2D(size.x - 16.f, 40.f), 18, TextAlign::kRight);
    if (mLevel->theme->dark) {
        mLanternBack = icon(a.white, Rect(570.f, 22.f, 220.f, 20.f));
        em.GetComponent<SpriteComponent>(mLanternBack).color = sf::Color(20, 20, 40, 200);
        mLanternFill = icon(a.white, Rect(573.f, 25.f, 214.f, 14.f));
        EntityID label = text(Point2D(800.f, 18.f), 20, TextAlign::kLeft);
        em.GetComponent<TextComponent>(label).text = "Lantern";
    }
    mBuilt = true;
}

tSystemReturn HudSystem::Run(EngineView*, Scene* scene) {
    if (!mBuilt) Build(scene);
    Entities& em = scene->GetEntityManager();
    const Assets& a = mCtx->assets;
    const PlayerComponent* p = em.TryGetComponent<PlayerComponent>(mLevel->player);
    if (!p) return kContinue;

    for (std::size_t i = 0; i < mHearts.size(); ++i) {
        SpriteComponent& heart = em.GetComponent<SpriteComponent>(mHearts[i]);
        heart.sprite = static_cast<int>(i) < p->hearts ? a.heartFull : a.heartEmpty;
    }
    em.GetComponent<TextComponent>(mGemText).text =
        std::to_string(mLevel->gems) + "/" + std::to_string(mLevel->totalGems);
    for (std::size_t i = 0; i < mStars.size(); ++i) {
        SpriteComponent& star = em.GetComponent<SpriteComponent>(mStars[i]);
        const bool have = static_cast<int>(i) < mLevel->stars;
        star.color = have ? sf::Color::White : sf::Color(40, 40, 70, 150);
        star.shader = have ? scene->GetShaderManager().GetShader("shimmer") : nullptr;
    }
    SpriteComponent& key = em.GetComponent<SpriteComponent>(mKeyIcon);
    key.color = p->hasKey ? sf::Color::White : sf::Color(40, 40, 70, 150);
    em.GetComponent<TextComponent>(mScoreText).text = "SCORE " + std::to_string(mCtx->session.score);
    em.GetComponent<TextComponent>(mInfoText).text = mLevel->name + "   " + FormatTime(mLevel->time);
    if (SpriteComponent* fill = em.TryGetComponent<SpriteComponent>(mLanternFill)) {
        fill->bounds.width = 214.f * p->lantern;
        const float t = p->lantern;
        fill->color = t > 0.3f ? sf::Color(255, 200, 90) : sf::Color(255, 90, 60);
    }
    return kContinue;
}

const std::string& MenuSystem::GetName() const {
    static std::string name("MenuSystem");
    return name;
}

tSystemReturn MenuSystem::Run(EngineView* engine, Scene* scene) {
    Entities& em = scene->GetEntityManager();
    const ECSEngine::InputManager& input = engine->GetInputManager();
    ECSEngine::SoundManager& sounds = engine->GetSoundManager();

    em.ForEach<MenuComponent>([&](EntityID, MenuComponent& menu) {
        const int count = static_cast<int>(menu.items.size());
        if (count == 0) return;
        if (input.WasAnyPressed({Key::Up, Key::W})) {
            menu.selected = (menu.selected + count - 1) % count;
            sounds.PlaySound("move", 50.f, 1.4f);
        }
        if (input.WasAnyPressed({Key::Down, Key::S})) {
            menu.selected = (menu.selected + 1) % count;
            sounds.PlaySound("move", 50.f, 1.4f);
        }
        for (int i = 0; i < count && i < static_cast<int>(menu.itemTexts.size()); ++i) {
            if (TextComponent* text = em.TryGetComponent<TextComponent>(menu.itemTexts[static_cast<std::size_t>(i)])) {
                const bool selected = i == menu.selected;
                text->fill = selected ? sf::Color(255, 220, 90) : sf::Color(235, 235, 255);
                text->size = selected ? 40u : 34u;
                if (selected) {
                    if (LocationComponent* cursor = em.TryGetComponent<LocationComponent>(menu.cursor)) {
                        cursor->loc = Point2D(text->position.x - 200.f, text->position.y - 4.f);
                    }
                }
            }
        }
        if (input.WasAnyPressed({Key::Enter, Key::Space}) && menu.onSelect) {
            sounds.PlaySound("select", 60.f, 1.2f);
            const auto callback = menu.onSelect;
            callback(menu.selected);
        } else if (input.WasPressed(Key::Escape) && menu.onBack) {
            const auto callback = menu.onBack;
            callback();
        }
    });
    return kContinue;
}
}
