#include "Scenes.h"

#include <cmath>
#include <cstdio>
#include <functional>
#include <initializer_list>
#include <iostream>
#include <utility>
#include <vector>

#include "CameraSystem.h"
#include "CollisionSystem.h"
#include "GameSystems.h"
#include "GravitySystem.h"
#include "Level.h"
#include "MovementSystem.h"
#include "ParticleSystem.h"
#include "SpriteSystem.h"
#include "TextSystem.h"

namespace Starhopper {
using Key = sf::Keyboard::Key;
using SpriteSystemT = ECSEngine::SpriteSystem<STARHOPPER_COMPONENTS>;
using TextSystemT = ECSEngine::TextSystem<STARHOPPER_COMPONENTS>;
using MovementSystemT = ECSEngine::MovementSystem<STARHOPPER_COMPONENTS>;
using GravitySystemT = ECSEngine::GravitySystem<STARHOPPER_COMPONENTS>;
using CollisionSystemT = ECSEngine::CollisionSystem<STARHOPPER_COMPONENTS>;
using CameraSystemT = ECSEngine::CameraSystem<STARHOPPER_COMPONENTS>;
using ParticleSystemT = ECSEngine::ParticleSystem<STARHOPPER_COMPONENTS>;

namespace {
constexpr int kUiParticles = Layer::kHudTop + 5;

class KeyActionSystem : public System {
public:
    explicit KeyActionSystem(float delay = 0.4f) : mDelay(delay) {}
    const std::string& GetName() const override {
        static std::string name("KeyActionSystem");
        return name;
    }
    void Bind(std::initializer_list<Key> keys, std::function<void()> action) {
        mBindings.push_back({std::vector<Key>(keys), std::move(action)});
    }
    tSystemReturn Run(EngineView* engine, Scene* scene) override {
        if (scene->GetTime() < mDelay) return kContinue;
        const ECSEngine::InputManager& input = engine->GetInputManager();
        for (const Binding& binding : mBindings) {
            for (Key key : binding.keys) {
                if (input.WasPressed(key)) {
                    engine->GetSoundManager().PlaySound("select", 60.f, 1.2f);
                    binding.action();
                    return kContinue;
                }
            }
        }
        return kContinue;
    }

private:
    struct Binding {
        std::vector<Key> keys;
        std::function<void()> action;
    };
    std::vector<Binding> mBindings;
    float mDelay;
};

class MenuBackdropSystem : public System {
public:
    explicit MenuBackdropSystem(float worldWidth) : mWorldWidth(worldWidth) {}
    const std::string& GetName() const override {
        static std::string name("MenuBackdropSystem");
        return name;
    }
    tSystemReturn Run(EngineView*, Scene* scene) override {
        ECSEngine::WindowManager& wm = scene->GetWindowManager();
        const Point2D size = wm.GetSceneSize();
        const float t = scene->GetTime();
        const float x = size.x * 0.5f + (1.f - std::cos(t * 0.04f)) * 0.5f * (mWorldWidth - size.x);
        wm.SetWorldCenter(Point2D(x, size.y * 0.5f));

        const Rect view = wm.GetVisibleWorldRect();
        Entities& em = scene->GetEntityManager();
        em.ForEach<LocationComponent, MovementComponent, SpriteComponent>(
            [&](EntityID id, LocationComponent& loc, MovementComponent&, SpriteComponent&) {
                if (em.HasComponent<ParticleComponent>(id)) return;
                if (loc.loc.x > view.Right() + 150.f) loc.Teleport(Point2D(view.Left() - 140.f, loc.loc.y));
                if (loc.loc.x < view.Left() - 260.f) loc.Teleport(Point2D(view.Right() + 100.f, loc.loc.y));
            });
        return kContinue;
    }

private:
    float mWorldWidth;
};

class CelebrationSystem : public System {
public:
    CelebrationSystem(std::shared_ptr<GameContext> ctx, EntityID dancer, Point2D dancerBase)
        : mCtx(std::move(ctx)), mDancer(dancer), mBase(dancerBase) {}
    const std::string& GetName() const override {
        static std::string name("CelebrationSystem");
        return name;
    }
    tSystemReturn Run(EngineView* engine, Scene* scene) override {
        Entities& em = scene->GetEntityManager();
        const Point2D size = scene->GetWindowManager().GetSceneSize();
        mTimer -= engine->GetDeltaTime();
        if (mTimer <= 0.f) {
            mTimer = Random::Float(0.25f, 0.6f);
            static const sf::Color kColors[] = {sf::Color(255, 120, 120), sf::Color(255, 220, 100),
                                                sf::Color(120, 220, 255), sf::Color(200, 140, 255),
                                                sf::Color(140, 255, 160)};
            ParticleParams p;
            p.sprite = mCtx->assets.sparkle;
            p.minSpeed = 120.f;
            p.maxSpeed = 360.f;
            p.drag = 1.6f;
            p.gravity = 160.f;
            p.minLife = 0.8f;
            p.maxLife = 1.4f;
            p.startSize = 14.f;
            p.endSize = 2.f;
            p.spin = 300.f;
            p.additive = true;
            p.startColor = kColors[Random::Int(0, 4)];
            p.endColor = sf::Color(p.startColor.r, p.startColor.g, p.startColor.b, 0);
            p.layer = Layer::kGlow;
            ECSEngine::SpawnParticles(em, Point2D(Random::Float(100.f, size.x - 100.f),
                                                  Random::Float(80.f, size.y * 0.45f)),
                                      p, 45);
            engine->GetSoundManager().PlaySound("stomp", 25.f, Random::Float(0.5f, 0.8f));
        }
        if (LocationComponent* loc = em.TryGetComponent<LocationComponent>(mDancer)) {
            const float hop = std::fabs(std::sin(scene->GetTime() * 4.f));
            loc->loc = mBase - Point2D(0.f, hop * 60.f);
            if (SpriteComponent* sprite = em.TryGetComponent<SpriteComponent>(mDancer)) {
                sprite->sprite = hop > 0.15f ? mCtx->assets.playerJump : mCtx->assets.playerFront;
            }
        }
        return kContinue;
    }

private:
    std::shared_ptr<GameContext> mCtx;
    EntityID mDancer;
    Point2D mBase;
    float mTimer = 0.f;
};

SpriteSystemT* AddDrawingSystems(Scene& scene) {
    auto& sm = scene.GetSystemManager();
    SpriteSystemT* sprites = sm.AddSystem(std::make_unique<SpriteSystemT>());
    sprites->SetLayerScreenSpace(Layer::kSky);
    sprites->SetLayerParallax(Layer::kFar, Point2D(0.1f, 0.05f));
    sprites->SetLayerParallax(Layer::kMid, Point2D(0.3f, 0.15f));
    sprites->SetLayerParallax(Layer::kNear, Point2D(0.55f, 0.3f));
    sprites->SetLayerScreenSpace(Layer::kDarkness);
    sprites->SetLayerScreenSpace(Layer::kHud);
    sprites->SetLayerScreenSpace(Layer::kHudTop);
    sprites->SetLayerScreenSpace(kUiParticles);
    sm.AddSystem(std::make_unique<TextSystemT>());
    return sprites;
}

void RegisterShaders(Scene& scene, const std::string& resourcePath,
                     std::initializer_list<const char*> names) {
    for (const char* name : names) {
        scene.GetShaderManager().RegisterShader(resourcePath + "shaders/" + name, name);
    }
}

EntityID AddText(Entities& em, const std::string& str, unsigned int size, Point2D pos,
                 TextAlign align = TextAlign::kCenter, sf::Color fill = sf::Color::White,
                 float outline = 3.f) {
    EntityID id = em.CreateEntity("text");
    TextComponent tc(str, size, pos, align);
    tc.fill = fill;
    tc.outline = sf::Color(30, 18, 60);
    tc.outlineThickness = outline;
    em.AddComponent(id, tc);
    return id;
}

EntityID AddIcon(Entities& em, SpriteID sprite, Rect rect, int layer = Layer::kHudTop) {
    EntityID id = em.CreateEntity("icon");
    em.AddComponent(id, SpriteComponent(sprite, rect, layer));
    return id;
}

void BuildPanel(Scene& scene, const Assets& a, sf::Color fill, sf::Color border) {
    Entities& em = scene.GetEntityManager();
    const Point2D size = scene.GetWindowManager().GetSceneSize();
    em.GetComponent<SpriteComponent>(AddIcon(em, a.white, Rect(0.f, 0.f, size.x, size.y), Layer::kHud))
        .color = fill;
    const float t = 5.f;
    const Rect edges[] = {Rect(0.f, 0.f, size.x, t), Rect(0.f, size.y - t, size.x, t),
                          Rect(0.f, 0.f, t, size.y), Rect(size.x - t, 0.f, t, size.y)};
    for (const Rect& r : edges) {
        em.GetComponent<SpriteComponent>(AddIcon(em, a.white, r, Layer::kHud)).color = border;
    }
}

void AddPanelSparkles(Scene& scene, const Assets& a, sf::Color color) {
    Entities& em = scene.GetEntityManager();
    const Point2D size = scene.GetWindowManager().GetSceneSize();
    EntityID id = em.CreateEntity("sparkles");
    em.AddComponent(id, LocationComponent(size * 0.5f));
    EmitterComponent emitter;
    emitter.rate = 14.f;
    emitter.params.sprite = a.sparkle;
    emitter.params.layer = kUiParticles;
    emitter.params.additive = true;
    emitter.params.minSpeed = 10.f;
    emitter.params.maxSpeed = 40.f;
    emitter.params.minLife = 1.f;
    emitter.params.maxLife = 2.f;
    emitter.params.startSize = 12.f;
    emitter.params.endSize = 0.f;
    emitter.params.spin = 120.f;
    emitter.params.startColor = color;
    emitter.params.endColor = sf::Color(color.r, color.g, color.b, 0);
    emitter.params.spawnJitter = Point2D(size.x * 0.6f, size.y * 0.6f);
    em.AddComponent(id, emitter);
}

EntityID BuildMenu(Scene& scene, const Assets& a, const std::vector<std::string>& items, Point2D top,
                   float spacing, std::function<void(int)> onSelect, std::function<void()> onBack) {
    Entities& em = scene.GetEntityManager();
    MenuComponent menu;
    menu.items = items;
    for (std::size_t i = 0; i < items.size(); ++i) {
        menu.itemTexts.push_back(AddText(em, items[i], 34,
                                         top + Point2D(0.f, spacing * static_cast<float>(i)),
                                         TextAlign::kCenter, sf::Color::White, 4.f));
    }
    menu.cursor = em.CreateEntity("cursor");
    em.AddComponent(menu.cursor, LocationComponent(top));
    SpriteComponent cursor(a.playerWalk[0], Rect(0.f, 0.f, 56.f, 56.f), Layer::kHudTop);
    cursor.PlayAnimation(a.playerWalk, 0.18f);
    em.AddComponent(menu.cursor, cursor);
    menu.onSelect = std::move(onSelect);
    menu.onBack = std::move(onBack);
    EntityID id = em.CreateEntity("menu");
    em.AddComponent(id, menu);
    return id;
}

std::string FormatTime(float seconds) {
    const int total = static_cast<int>(seconds);
    char buffer[16];
    std::snprintf(buffer, sizeof(buffer), "%d:%02d", total / 60, total % 60);
    return buffer;
}

ScenePtr MakeOverlay(const std::shared_ptr<GameContext>& ctx, const std::string& name,
                     const Rect& rect, sf::Color backdrop) {
    ScenePtr scene = ctx->engine->MakeScene();
    scene->SetName(name);
    scene->SetTransparent(true);
    scene->SetPausesBelow(true);
    scene->SetBackdrop(backdrop);
    scene->SetSceneRect(rect);
    return scene;
}

void AddUiSystems(Scene& scene) {
    scene.GetSystemManager().AddSystem(std::make_unique<MovementSystemT>());
    scene.GetSystemManager().AddSystem(std::make_unique<ParticleSystemT>());
}
}

void StartNewGame(const std::shared_ptr<GameContext>& ctx) {
    ctx->session.Reset();
    if (ScenePtr game = MakeGameScene(ctx, ctx->startLevel)) ctx->engine->AddScene(game);
}

void ReplaceLevel(const std::shared_ptr<GameContext>& ctx, int level) {
    ctx->engine->PopScene();
    ctx->engine->PopScene();
    if (level >= kLevelCount) {
        ctx->engine->AddScene(MakeVictoryScene(ctx));
    } else if (ScenePtr game = MakeGameScene(ctx, level)) {
        ctx->engine->AddScene(game);
    }
}

void QuitToMenu(const std::shared_ptr<GameContext>& ctx) {
    ctx->engine->PopScene();
    ctx->engine->PopScene();
}

ScenePtr MakeMenuScene(const std::shared_ptr<GameContext>& ctx) {
    const Assets& a = ctx->assets;
    ScenePtr scene = ctx->engine->MakeScene();
    scene->SetName("menu");
    RegisterShaders(*scene, ctx->resourcePath, {"shimmer"});
    Entities& em = scene->GetEntityManager();
    const Point2D size = scene->GetWindowManager().GetSceneSize();
    constexpr float kWorldWidth = 5200.f;

    auto& sm = scene->GetSystemManager();
    sm.AddSystem(std::make_unique<MenuSystem>(ctx));
    sm.AddSystem(std::make_unique<MenuBackdropSystem>(kWorldWidth));
    sm.AddSystem(std::make_unique<MovementSystemT>());
    sm.AddSystem(std::make_unique<ParticleSystemT>());
    AddDrawingSystems(*scene);

    const Theme& theme = a.themes[0];
    BuildBackground(*scene, theme, kWorldWidth, size.y);
    const float groundY = size.y - 2.f * kTileSize;
    for (float x = -kTileSize * 4; x < kWorldWidth + kTileSize * 4; x += kTileSize) {
        const EntityID top = em.CreateEntity("ground");
        em.AddComponent(top, LocationComponent(Point2D(x, groundY)));
        em.AddComponent(top, SpriteComponent(theme.terrain.Solid(true, false, false, false), Rect(0.f, 0.f, kTileSize, kTileSize), Layer::kTiles));
        const EntityID below = em.CreateEntity("ground");
        em.AddComponent(below, LocationComponent(Point2D(x, groundY + kTileSize)));
        em.AddComponent(below, SpriteComponent(theme.terrain.Solid(false, false, false, false), Rect(0.f, 0.f, kTileSize, kTileSize), Layer::kTiles));
        if (Random::Int(0, 3) == 0) {
            const EntityID decor = em.CreateEntity("decor");
            em.AddComponent(decor, LocationComponent(Point2D(x, groundY - kTileSize)));
            em.AddComponent(decor, SpriteComponent(theme.decor[static_cast<std::size_t>(Random::Int(0, static_cast<int>(theme.decor.size()) - 1))],
                                                   Rect(0.f, 0.f, kTileSize, kTileSize), Layer::kDecorBack));
        }
    }

    auto walker = [&](const std::vector<SpriteID>& frames, float x, float speed, Rect bounds, bool faceRight) {
        const EntityID id = em.CreateEntity("walker");
        em.AddComponent(id, LocationComponent(Point2D(x, groundY)));
        em.AddComponent(id, MovementComponent(Point2D(speed, 0.f)));
        SpriteComponent sprite(frames[0], bounds, Layer::kPlayer);
        sprite.PlayAnimation(frames, 0.16f);
        sprite.flipX = faceRight;
        em.AddComponent(id, sprite);
    };
    const Rect alien(-20.f, -93.f, 96.f, 96.f), critter(0.f, -64.f, 64.f, 64.f);
    walker(a.playerWalk, 900.f, 140.f, alien, false);
    walker(a.slime, 700.f, 140.f, critter, true);
    walker(a.snail, 300.f, 140.f, critter, true);
    walker(a.friendWalk, 1300.f, 140.f, alien, false);
    walker(a.mouse, 1700.f, 140.f, critter, true);

    AddText(em, "STARHOPPER", 104, Point2D(size.x * 0.5f, 40.f), TextAlign::kCenter,
            sf::Color(255, 214, 90), 9.f);
    AddText(em, "a tiny space-suit platformer", 28, Point2D(size.x * 0.5f, 170.f),
            TextAlign::kCenter, sf::Color(235, 245, 255), 4.f);
    sf::Shader* shimmer = scene->GetShaderManager().GetShader("shimmer");
    for (int i = 0; i < 2; ++i) {
        const EntityID star = AddIcon(em, a.star, Rect(i == 0 ? 210.f : size.x - 290.f, 50.f, 80.f, 80.f));
        em.GetComponent<SpriteComponent>(star).shader = shimmer;
    }

    BuildMenu(*scene, a, {"Start Game", "How to Play", "Quit"}, Point2D(size.x * 0.5f, 270.f), 64.f,
              [ctx](int choice) {
                  if (choice == 0) {
                      StartNewGame(ctx);
                  } else if (choice == 1) {
                      ctx->engine->AddScene(MakeHowToPlayScene(ctx));
                  } else {
                      ctx->engine->Quit();
                  }
              },
              [ctx]() { ctx->engine->Quit(); });

    AddText(em, "Up/Down or W/S: choose     Enter/Space: select     Esc: quit", 20,
            Point2D(size.x * 0.5f, size.y - 44.f), TextAlign::kCenter, sf::Color(255, 255, 255), 3.f);
    return scene;
}

ScenePtr MakeHowToPlayScene(const std::shared_ptr<GameContext>& ctx) {
    const Assets& a = ctx->assets;
    ScenePtr scene = MakeOverlay(ctx, "how-to-play", Rect(0.08f, 0.06f, 0.84f, 0.88f),
                                 sf::Color(0, 0, 10, 160));
    Entities& em = scene->GetEntityManager();
    const Point2D size = scene->GetWindowManager().GetSceneSize();
    AddUiSystems(*scene);
    auto* keys = scene->GetSystemManager().AddSystem(std::make_unique<KeyActionSystem>(0.2f));
    AddDrawingSystems(*scene);

    BuildPanel(*scene, a, sf::Color(24, 22, 60), sf::Color(255, 214, 90));
    AddText(em, "How to Play", 44, Point2D(size.x * 0.5f, 16.f), TextAlign::kCenter,
            sf::Color(255, 214, 90), 4.f);

    struct Line {
        SpriteID icon;
        const char* text;
    };
    const Line lines[] = {
        {a.playerWalk[0], "Move with A / D or the arrow keys"},
        {a.playerJump, "Jump with Space, W or Up - hold it to jump higher"},
        {a.gems[0], "Collect gems for points"},
        {a.star, "Each level hides 3 stars - can you find them all?"},
        {a.themes[0].key, "Grab the key: it opens lock blocks and the exit door"},
        {a.slime[0], "Stomp on slimes, snails, mice and flies from above..."},
        {a.spikySlime[0], "...but never touch spiky slimes, fish or saw blades"},
        {a.springUp, "Springs launch you up to high ledges"},
        {a.themes[0].flagFrames[0], "Touch flags (or torches) to save a checkpoint"},
        {a.heartFull, "3 hearts per level: water, lava and pits cost one each"},
        {a.torchLit[0], "In the caverns your lantern fades: light torches, grab crystals"},
    };
    float y = 84.f;
    for (const Line& line : lines) {
        AddIcon(em, line.icon, Rect(48.f, y - 4.f, 44.f, 44.f));
        AddText(em, line.text, 24, Point2D(110.f, y + 2.f), TextAlign::kLeft, sf::Color(235, 240, 255), 2.f);
        y += 44.f;
    }
    AddText(em, "Esc or P pauses the game.      Press Enter or Esc to go back", 22,
            Point2D(size.x * 0.5f, size.y - 46.f), TextAlign::kCenter, sf::Color(255, 214, 90), 2.f);
    AddPanelSparkles(*scene, a, sf::Color(255, 230, 150, 200));

    std::weak_ptr<Scene> weak = scene;
    keys->Bind({Key::Enter, Key::Escape, Key::Space}, [weak]() {
        if (ScenePtr self = weak.lock()) self->Close();
    });
    return scene;
}

ScenePtr MakeGameScene(const std::shared_ptr<GameContext>& ctx, int level) {
    LevelData data;
    std::string error;
    const std::string path = ctx->resourcePath + "levels/level" + std::to_string(level + 1) + ".txt";
    if (!LoadLevelFile(path, data, error)) {
        std::cerr << "Unable to load level: " << error << "\n";
        return nullptr;
    }

    ScenePtr scene = ctx->engine->MakeScene();
    scene->SetName("level-" + std::to_string(level + 1));
    RegisterShaders(*scene, ctx->resourcePath, {"shimmer", "liquid", "flash", "lantern"});

    auto state = std::make_shared<LevelState>();
    state->index = level;
    BuildLevel(*scene, ctx->assets, data, *state);

    ctx->session.level = level;
    ctx->session.scoreAtLevelStart = ctx->session.score;

    auto& sm = scene->GetSystemManager();
    sm.AddSystem(std::make_unique<GameFlowSystem>(ctx, state));
    sm.AddSystem(std::make_unique<PlayerSystem>(ctx, state));
    sm.AddSystem(std::make_unique<EnemySystem>(ctx, state));
    sm.AddSystem(std::make_unique<GravitySystemT>());
    sm.AddSystem(std::make_unique<MovementSystemT>());
    sm.AddSystem(std::make_unique<CollisionSystemT>());
    sm.AddSystem(std::make_unique<InteractionSystem>(ctx, state));
    sm.AddSystem(std::make_unique<ParticleSystemT>());
    sm.AddSystem(std::make_unique<EffectsSystem>(ctx, state));
    sm.AddSystem(std::make_unique<CameraSystemT>());
    sm.AddSystem(std::make_unique<LanternSystem>(ctx, state));
    sm.AddSystem(std::make_unique<HudSystem>(ctx, state));
    AddDrawingSystems(*scene);
    return scene;
}

ScenePtr MakePauseScene(const std::shared_ptr<GameContext>& ctx) {
    const Assets& a = ctx->assets;
    ScenePtr scene = MakeOverlay(ctx, "pause", Rect(0.32f, 0.2f, 0.36f, 0.6f), sf::Color(0, 0, 20, 140));
    Entities& em = scene->GetEntityManager();
    const Point2D size = scene->GetWindowManager().GetSceneSize();
    auto& sm = scene->GetSystemManager();
    sm.AddSystem(std::make_unique<MenuSystem>(ctx));
    auto* keys = sm.AddSystem(std::make_unique<KeyActionSystem>(0.2f));
    AddUiSystems(*scene);
    AddDrawingSystems(*scene);

    BuildPanel(*scene, a, sf::Color(24, 22, 60), sf::Color(120, 220, 255));
    AddText(em, "PAUSED", 56, Point2D(size.x * 0.5f, 28.f), TextAlign::kCenter, sf::Color(120, 220, 255), 5.f);
    AddPanelSparkles(*scene, a, sf::Color(140, 220, 255, 220));

    std::weak_ptr<Scene> weak = scene;
    auto resume = [weak]() {
        if (ScenePtr self = weak.lock()) self->Close();
    };
    BuildMenu(*scene, a, {"Resume", "Restart Level", "Quit to Menu"}, Point2D(size.x * 0.5f + 20.f, 150.f),
              70.f,
              [ctx, resume](int choice) {
                  if (choice == 0) {
                      resume();
                  } else if (choice == 1) {
                      ctx->session.score = ctx->session.scoreAtLevelStart;
                      ReplaceLevel(ctx, ctx->session.level);
                  } else {
                      QuitToMenu(ctx);
                  }
              },
              resume);
    keys->Bind({Key::P}, resume);
    AddText(em, "Score: " + std::to_string(ctx->session.score), 24, Point2D(size.x * 0.5f, size.y - 60.f),
            TextAlign::kCenter, sf::Color(255, 240, 180), 2.f);
    return scene;
}

ScenePtr MakeLevelCompleteScene(const std::shared_ptr<GameContext>& ctx) {
    const Assets& a = ctx->assets;
    const int level = ctx->session.level;
    const LevelResult& r = ctx->session.results[static_cast<std::size_t>(level)];
    ScenePtr scene = MakeOverlay(ctx, "level-complete", Rect(0.24f, 0.13f, 0.52f, 0.74f), sf::Color(0, 0, 0, 110));
    Entities& em = scene->GetEntityManager();
    const Point2D size = scene->GetWindowManager().GetSceneSize();
    RegisterShaders(*scene, ctx->resourcePath, {"shimmer"});
    AddUiSystems(*scene);
    auto* keys = scene->GetSystemManager().AddSystem(std::make_unique<KeyActionSystem>(0.8f));
    AddDrawingSystems(*scene);

    BuildPanel(*scene, a, sf::Color(24, 22, 60), sf::Color(255, 214, 90));
    AddText(em, "Level Complete!", 52, Point2D(size.x * 0.5f, 20.f), TextAlign::kCenter, sf::Color(255, 214, 90), 5.f);
    AddText(em, a.themes[static_cast<std::size_t>(level)].name, 28, Point2D(size.x * 0.5f, 88.f));

    const float left = 120.f;
    float y = 150.f;
    AddIcon(em, a.gems[0], Rect(left - 60.f, y - 6.f, 48.f, 48.f));
    AddText(em, "Gems   " + std::to_string(r.gems) + " / " + std::to_string(r.totalGems), 30,
            Point2D(left, y), TextAlign::kLeft);
    y += 60.f;
    sf::Shader* shimmer = scene->GetShaderManager().GetShader("shimmer");
    for (int i = 0; i < r.totalStars; ++i) {
        const EntityID star = AddIcon(em, a.star, Rect(left + static_cast<float>(i) * 60.f, y - 8.f, 56.f, 56.f));
        SpriteComponent& sprite = em.GetComponent<SpriteComponent>(star);
        if (i < r.stars) sprite.shader = shimmer;
        else sprite.color = sf::Color(50, 50, 80, 170);
    }
    AddText(em, "Stars", 30, Point2D(left - 60.f + 40.f + 230.f, y), TextAlign::kLeft);
    y += 64.f;
    AddText(em, "Time   " + FormatTime(r.time), 30, Point2D(left, y), TextAlign::kLeft);
    y += 52.f;
    AddText(em, "Level score   " + std::to_string(r.score), 30, Point2D(left, y), TextAlign::kLeft);
    y += 52.f;
    AddText(em, "Total score   " + std::to_string(ctx->session.score), 30, Point2D(left, y),
            TextAlign::kLeft, sf::Color(255, 240, 180));
    const bool last = level + 1 >= kLevelCount;
    AddText(em, last ? "Press Enter to finish your journey" : "Press Enter for the next level", 26,
            Point2D(size.x * 0.5f, size.y - 58.f), TextAlign::kCenter, sf::Color(120, 220, 255));
    AddPanelSparkles(*scene, a, sf::Color(255, 220, 120, 220));

    keys->Bind({Key::Enter, Key::Space}, [ctx, level]() { ReplaceLevel(ctx, level + 1); });
    return scene;
}

ScenePtr MakeGameOverScene(const std::shared_ptr<GameContext>& ctx) {
    const Assets& a = ctx->assets;
    ScenePtr scene = MakeOverlay(ctx, "game-over", Rect(0.3f, 0.24f, 0.4f, 0.52f), sf::Color(60, 0, 10, 150));
    Entities& em = scene->GetEntityManager();
    const Point2D size = scene->GetWindowManager().GetSceneSize();
    auto& sm = scene->GetSystemManager();
    sm.AddSystem(std::make_unique<MenuSystem>(ctx));
    AddUiSystems(*scene);
    AddDrawingSystems(*scene);

    BuildPanel(*scene, a, sf::Color(40, 16, 40), sf::Color(255, 110, 110));
    AddText(em, "Out of hearts!", 48, Point2D(size.x * 0.5f, 26.f), TextAlign::kCenter, sf::Color(255, 130, 130), 5.f);
    AddIcon(em, a.playerHit, Rect(size.x * 0.5f - 48.f, 92.f, 96.f, 96.f));
    BuildMenu(*scene, a, {"Retry Level", "Main Menu"}, Point2D(size.x * 0.5f + 20.f, 214.f), 64.f,
              [ctx](int choice) {
                  if (choice == 0) {
                      ctx->session.score = ctx->session.scoreAtLevelStart;
                      ReplaceLevel(ctx, ctx->session.level);
                  } else {
                      QuitToMenu(ctx);
                  }
              },
              nullptr);
    return scene;
}

ScenePtr MakeVictoryScene(const std::shared_ptr<GameContext>& ctx) {
    const Assets& a = ctx->assets;
    const GameSession& session = ctx->session;
    ScenePtr scene = ctx->engine->MakeScene();
    scene->SetName("victory");
    RegisterShaders(*scene, ctx->resourcePath, {"shimmer"});
    Entities& em = scene->GetEntityManager();
    const Point2D size = scene->GetWindowManager().GetSceneSize();

    const Point2D dancerBase(size.x * 0.5f - 48.f, size.y - 2.f * kTileSize - 93.f);
    const EntityID dancer = em.CreateEntity("dancer");
    em.AddComponent(dancer, LocationComponent(dancerBase));
    em.AddComponent(dancer, SpriteComponent(a.playerFront, Rect(0.f, 0.f, 96.f, 96.f), Layer::kPlayer));

    auto& sm = scene->GetSystemManager();
    auto* keys = sm.AddSystem(std::make_unique<KeyActionSystem>(1.0f));
    sm.AddSystem(std::make_unique<CelebrationSystem>(ctx, dancer, dancerBase));
    sm.AddSystem(std::make_unique<GravitySystemT>());
    sm.AddSystem(std::make_unique<MovementSystemT>());
    sm.AddSystem(std::make_unique<ParticleSystemT>());
    AddDrawingSystems(*scene);

    const Theme& theme = a.themes[1];
    BuildBackground(*scene, theme, size.x, size.y);
    for (float x = 0.f; x < size.x; x += kTileSize) {
        const EntityID top = em.CreateEntity("ground");
        em.AddComponent(top, LocationComponent(Point2D(x, size.y - 2.f * kTileSize)));
        em.AddComponent(top, SpriteComponent(theme.terrain.Solid(true, false, false, false), Rect(0.f, 0.f, kTileSize, kTileSize), Layer::kTiles));
        const EntityID below = em.CreateEntity("ground");
        em.AddComponent(below, LocationComponent(Point2D(x, size.y - kTileSize)));
        em.AddComponent(below, SpriteComponent(theme.terrain.Solid(false, false, false, false), Rect(0.f, 0.f, kTileSize, kTileSize), Layer::kTiles));
    }

    const EntityID board = AddIcon(em, a.white, Rect(140.f, 150.f, size.x - 280.f, 280.f), Layer::kHud);
    em.GetComponent<SpriteComponent>(board).color = sf::Color(24, 22, 60, 200);
    AddText(em, "You made it home!", 76, Point2D(size.x * 0.5f, 30.f), TextAlign::kCenter, sf::Color(255, 214, 90), 7.f);
    float y = 170.f;
    for (int i = 0; i < kLevelCount; ++i) {
        const LevelResult& r = session.results[static_cast<std::size_t>(i)];
        char line[160];
        std::snprintf(line, sizeof(line), "%d. %-16s  gems %2d/%-2d   stars %d/%d   time %s   score %d", i + 1,
                      a.themes[static_cast<std::size_t>(i)].name.c_str(), r.gems, r.totalGems, r.stars,
                      r.totalStars, FormatTime(r.time).c_str(), r.score);
        AddText(em, line, 24, Point2D(180.f, y), TextAlign::kLeft, sf::Color(235, 240, 255), 2.f);
        y += 44.f;
    }
    y += 16.f;
    const int stars = session.TotalStars();
    AddText(em, "Final score: " + std::to_string(session.score), 40, Point2D(size.x * 0.5f, y),
            TextAlign::kCenter, sf::Color(255, 240, 180), 4.f);
    y += 58.f;
    std::string rank = stars >= 9 ? "Master Starhopper - every star found!"
                       : stars >= 6 ? "Star Collector"
                       : stars >= 3 ? "Space Explorer"
                                    : "Rookie Astronaut";
    AddText(em, "Stars " + std::to_string(stars) + "/9   -   Total time " + FormatTime(session.TotalTime()) +
                    "   -   " + rank,
            26, Point2D(size.x * 0.5f, y), TextAlign::kCenter, sf::Color(120, 220, 255), 3.f);
    AddText(em, "Thanks for playing!  Press Enter to return to the menu", 24,
            Point2D(size.x * 0.5f, size.y - 52.f), TextAlign::kCenter, sf::Color::White, 3.f);

    std::weak_ptr<Scene> weak = scene;
    keys->Bind({Key::Enter, Key::Escape, Key::Space}, [weak]() {
        if (ScenePtr self = weak.lock()) self->Close();
    });
    return scene;
}
}
