#include "Level.h"

#include <algorithm>
#include <fstream>
#include <iostream>

namespace Starhopper {
namespace {
std::string Trim(const std::string& s) {
    const auto begin = s.find_first_not_of(" \t\r\n");
    if (begin == std::string::npos) return "";
    const auto end = s.find_last_not_of(" \t\r\n");
    return s.substr(begin, end - begin + 1);
}

EntityID MakeSprite(Entities& em, const std::string& name, Point2D location, SpriteID sprite,
                    Rect bounds, int layer) {
    EntityID id = em.CreateEntity(name);
    em.AddComponent(id, LocationComponent(location));
    em.AddComponent(id, SpriteComponent(sprite, bounds, layer));
    return id;
}

const Rect kTileRect(0.f, 0.f, kTileSize, kTileSize);

EntityID MakeGlow(Entities& em, const Assets& assets, Point2D center, float size, sf::Color color) {
    EntityID glow = MakeSprite(em, "glow", center, assets.glow,
                               Rect(-size * 0.5f, -size * 0.5f, size, size), Layer::kGlow);
    SpriteComponent& sprite = em.GetComponent<SpriteComponent>(glow);
    sprite.additive = true;
    sprite.color = color;
    return glow;
}

void AddLight(Entities& em, const Assets& assets, EntityID owner, float radius, Point2D offset,
              float glowSize, sf::Color glowColor, bool active = true) {
    LightComponent light;
    light.radius = radius;
    light.offset = offset;
    light.active = active;
    light.flicker = 0.06f;
    const Point2D center = em.GetComponent<LocationComponent>(owner).loc + offset;
    light.glow = MakeGlow(em, assets, center, glowSize, glowColor);
    em.GetComponent<SpriteComponent>(light.glow).visible = active;
    em.AddComponent(owner, light);
}

void MakeEnemy(Entities& em, const Assets& a, char c, Point2D tl) {
    EnemyComponent enemy;
    enemy.origin = tl;
    Rect box;
    bool walker = true;
    int layer = Layer::kEnemies;
    switch (c) {
        case 's':
            enemy.kind = EnemyKind::kSlime;
            enemy.speed = 70.f;
            enemy.moveFrames = a.slime;
            enemy.deadSprite = a.slimeDead;
            box = Rect(10.f, 34.f, 44.f, 30.f);
            break;
        case 'x':
            enemy.kind = EnemyKind::kSpikySlime;
            enemy.speed = 55.f;
            enemy.stompable = false;
            enemy.moveFrames = a.spikySlime;
            enemy.deadSprite = a.spikyDead;
            box = Rect(10.f, 28.f, 44.f, 36.f);
            break;
        case 'n':
            enemy.kind = EnemyKind::kSnail;
            enemy.speed = 40.f;
            enemy.moveFrames = a.snail;
            enemy.deadSprite = a.snailShell;
            enemy.score = 75;
            box = Rect(6.f, 24.f, 52.f, 40.f);
            break;
        case 'm':
            enemy.kind = EnemyKind::kMouse;
            enemy.speed = 170.f;
            enemy.moveFrames = a.mouse;
            enemy.deadSprite = a.mouseDead;
            enemy.score = 100;
            box = Rect(8.f, 28.f, 48.f, 36.f);
            break;
        case 'f':
            enemy.kind = EnemyKind::kFly;
            enemy.speed = 1.1f;
            enemy.range = 160.f;
            enemy.moveFrames = a.fly;
            enemy.deadSprite = a.flyDead;
            enemy.score = 100;
            box = Rect(12.f, 14.f, 40.f, 36.f);
            walker = false;
            break;
        case 'b':
            enemy.kind = EnemyKind::kBee;
            enemy.speed = 1.6f;
            enemy.range = 110.f;
            enemy.moveFrames = a.bee;
            enemy.deadSprite = a.beeDead;
            enemy.score = 100;
            box = Rect(10.f, 14.f, 44.f, 38.f);
            walker = false;
            break;
        case 'F':
            enemy.kind = EnemyKind::kFish;
            enemy.stompable = false;
            enemy.moveFrames = a.fish;
            enemy.deadSprite = a.fish[0];
            enemy.timer = Random::Float(0.5f, 2.0f);
            box = Rect(12.f, 12.f, 40.f, 40.f);
            layer = Layer::kLiquid - 1;
            walker = false;
            break;
        case 'o':
        case 'O':
            enemy.kind = c == 'o' ? EnemyKind::kSaw : EnemyKind::kMovingSaw;
            enemy.stompable = false;
            enemy.speed = 1.2f;
            enemy.range = 160.f;
            enemy.moveFrames = a.saw;
            enemy.deadSprite = a.saw[0];
            box = Rect(8.f, 8.f, 48.f, 48.f);
            layer = Layer::kObjects;
            walker = false;
            break;
        default:
            return;
    }

    EntityID id = em.CreateEntity("enemy");
    em.AddComponent(id, LocationComponent(tl));
    SpriteComponent sprite(enemy.moveFrames[0], kTileRect, layer);
    sprite.PlayAnimation(enemy.moveFrames, enemy.kind == EnemyKind::kSaw ||
                                                   enemy.kind == EnemyKind::kMovingSaw
                                               ? 0.4f
                                               : 0.22f);
    em.AddComponent(id, sprite);
    CollisionComponent col(box, !walker);
    em.AddComponent(id, col);
    if (walker) {
        em.AddComponent(id, MovementComponent());
        em.AddComponent(id, GravityComponent());
    }
    if (enemy.kind == EnemyKind::kFish) {
        em.AddComponent(id, MovementComponent());
        GravityComponent gravity;
        gravity.scale = 0.f;
        em.AddComponent(id, gravity);
    }
    em.AddComponent(id, enemy);
}
}

bool LoadLevelFile(const std::string& path, LevelData& out, std::string& error) {
    std::ifstream in(path);
    if (!in) {
        error = "cannot open " + path;
        return false;
    }
    out = LevelData();
    bool inMap = false;
    std::string line;
    std::size_t width = 0;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (inMap) {
            out.rows.push_back(line);
            width = std::max(width, line.size());
            continue;
        }
        const std::string trimmed = Trim(line);
        if (trimmed.empty() || trimmed[0] == '#') continue;
        const auto colon = trimmed.find(':');
        if (colon == std::string::npos) continue;
        const std::string key = Trim(trimmed.substr(0, colon));
        const std::string value = Trim(trimmed.substr(colon + 1));
        if (key == "map") {
            inMap = true;
        } else if (key == "name") {
            out.name = value;
        } else if (key == "intro") {
            out.intro = value;
        } else if (key == "theme") {
            out.theme = std::clamp(std::atoi(value.c_str()), 0, kLevelCount - 1);
        } else if (key.rfind("sign", 0) == 0 && key.size() > 5) {
            out.signs[key.back()] = value;
        }
    }
    while (!out.rows.empty() && Trim(out.rows.back()).empty()) out.rows.pop_back();
    for (std::string& row : out.rows) row.resize(width, ' ');
    if (out.rows.empty()) {
        error = path + " has no map";
        return false;
    }
    return true;
}

void BuildBackground(Scene& scene, const Theme& theme, float worldWidth, float worldHeight) {
    Entities& em = scene.GetEntityManager();
    const Point2D size = scene.GetWindowManager().GetSceneSize();

    constexpr int kBands = 32;
    for (int i = 0; i < kBands; ++i) {
        const float t = static_cast<float>(i) / (kBands - 1);
        const float bandHeight = size.y / kBands;
        EntityID band = MakeSprite(em, "sky", Point2D(), ECSEngine::SpriteManager::kWhiteSprite,
                                   Rect(0.f, bandHeight * static_cast<float>(i), size.x,
                                        bandHeight + 1.f),
                                   Layer::kSky);
        auto mix = [t](std::uint8_t a, std::uint8_t b) {
            return static_cast<std::uint8_t>(Lerp(static_cast<float>(a), static_cast<float>(b), t));
        };
        em.GetComponent<SpriteComponent>(band).color =
            sf::Color(mix(theme.skyTop.r, theme.skyBottom.r), mix(theme.skyTop.g, theme.skyBottom.g),
                      mix(theme.skyTop.b, theme.skyBottom.b));
    }

    struct LayerSpec {
        const BackgroundLayer* layer;
        int index;
        Point2D parallax;
        float horizon;
    };
    const LayerSpec specs[] = {{&theme.far, Layer::kFar, {0.1f, 0.05f}, 0.16f},
                               {&theme.mid, Layer::kMid, {0.3f, 0.15f}, 0.26f},
                               {&theme.near, Layer::kNear, {0.55f, 0.3f}, 0.40f}};
    constexpr float kTile = 512.f;
    const float maxCamX = std::max(size.x * 0.5f, worldWidth - size.x * 0.5f);
    const float maxCamY = std::max(size.y * 0.5f, worldHeight - size.y * 0.5f);
    for (const LayerSpec& spec : specs) {
        const float xStart = size.x * 0.5f * spec.parallax.x - size.x * 0.5f - kTile;
        const float xEnd = spec.parallax.x * maxCamX + size.x * 0.5f + kTile;
        const float top = spec.horizon * size.y - size.y * 0.5f + maxCamY * spec.parallax.y;
        for (float x = xStart; x < xEnd; x += kTile) {
            EntityID hill = MakeSprite(em, "hills", Point2D(x, top), spec.layer->sprite,
                                       Rect(0.f, 0.f, kTile + 1.f, kTile), spec.index);
            em.GetComponent<SpriteComponent>(hill).color = spec.layer->tint;
        }
        EntityID fill = MakeSprite(em, "hills-fill", Point2D(xStart, top + kTile - 2.f),
                                   ECSEngine::SpriteManager::kWhiteSprite,
                                   Rect(0.f, 0.f, xEnd - xStart + kTile, 4000.f), spec.index);
        em.GetComponent<SpriteComponent>(fill).color = spec.layer->fill;
    }
}

void BuildLevel(Scene& scene, const Assets& a, const LevelData& data, LevelState& state) {
    Entities& em = scene.GetEntityManager();
    ECSEngine::ShaderManager& shaders = scene.GetShaderManager();
    sf::Shader* shimmer = shaders.GetShader("shimmer");
    sf::Shader* liquid = shaders.GetShader("liquid");
    sf::Shader* lantern = shaders.GetShader("lantern");

    const Theme& theme = a.themes[static_cast<std::size_t>(data.theme)];
    state.name = data.name;
    state.intro = data.intro;
    state.theme = &theme;

    const int width = data.Width();
    const int height = data.Height();
    EntityID mapEntity = em.CreateEntity("tilemap");
    TileMapComponent& map =
        em.AddComponent(mapEntity, TileMapComponent(width, height, kTileSize));
    state.worldRect = map.GetWorldRect();

    auto isTerrain = [&](int x, int y) {
        if (y < 0) return false;
        if (x < 0 || x >= width || y >= height) return true;
        const char c = data.At(x, y);
        return c == '#';
    };
    const std::size_t gemColor = data.theme == 0 ? 0 : (data.theme == 1 ? 2 : 3);
    const sf::Color warm(255, 190, 110, 150), cool(120, 230, 255, 140);

    EntityID playerId = kNullEntity;
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            const char c = data.At(x, y);
            const Point2D tl(static_cast<float>(x) * kTileSize, static_cast<float>(y) * kTileSize);
            switch (c) {
                case '#': {
                    map.Set(x, y, TileType::kSolid);
                    const bool up = isTerrain(x, y - 1), down = isTerrain(x, y + 1);
                    const bool left = isTerrain(x - 1, y), right = isTerrain(x + 1, y);
                    const SpriteID sprite = theme.terrain.Solid(!up, !down, !left, !right);
                    MakeSprite(em, "tile", tl, sprite, kTileRect, Layer::kTiles);
                    break;
                }
                case '=': {
                    map.Set(x, y, TileType::kOneWay);
                    const bool left = data.At(x - 1, y) == '=', right = data.At(x + 1, y) == '=';
                    SpriteID sprite = theme.terrain.platformMiddle;
                    if (!left && !right) sprite = theme.terrain.platformSingle;
                    else if (!left) sprite = theme.terrain.platformLeft;
                    else if (!right) sprite = theme.terrain.platformRight;
                    MakeSprite(em, "platform", tl, sprite, kTileRect, Layer::kTiles);
                    break;
                }
                case 'X':
                    map.Set(x, y, TileType::kSolid);
                    MakeSprite(em, "brick", tl, a.brick, kTileRect, Layer::kTiles);
                    break;
                case 'L': {
                    map.Set(x, y, TileType::kSolid);
                    EntityID lock = MakeSprite(em, "lock", tl, theme.lock, kTileRect, Layer::kTiles);
                    em.AddComponent(lock, LockComponent{x, y});
                    break;
                }
                case '~':
                case 'w': {
                    const bool surface = c == '~';
                    EntityID id = MakeSprite(em, "liquid", tl,
                                             surface ? (theme.lava ? a.lavaTop[0] : a.waterTop[0])
                                                     : (theme.lava ? a.lavaBody : a.waterBody),
                                             kTileRect, Layer::kLiquid);
                    SpriteComponent& sprite = em.GetComponent<SpriteComponent>(id);
                    sprite.shader = liquid;
                    if (surface && !theme.lava) sprite.PlayAnimation(a.waterTop, 0.6f);
                    em.AddComponent(id, CollisionComponent(surface ? Rect(0.f, 30.f, 64.f, 34.f)
                                                                   : kTileRect,
                                                           true));
                    em.AddComponent(id, HazardComponent{true});
                    if (surface && theme.lava) {
                        LightComponent light;
                        light.radius = 150.f;
                        light.offset = Point2D(32.f, 40.f);
                        light.flicker = 0.1f;
                        em.AddComponent(id, light);
                    }
                    break;
                }
                case '^': {
                    EntityID id = MakeSprite(em, "spikes", tl, a.spikes, kTileRect, Layer::kObjects);
                    em.AddComponent(id, CollisionComponent(Rect(8.f, 36.f, 48.f, 28.f), true));
                    em.AddComponent(id, HazardComponent{false});
                    break;
                }
                case 'j': {
                    EntityID id = MakeSprite(em, "spring", tl, a.springUp, kTileRect, Layer::kObjects);
                    em.AddComponent(id, CollisionComponent(Rect(8.f, 30.f, 48.f, 34.f), true));
                    SpringComponent spring;
                    spring.upSprite = a.springUp;
                    spring.downSprite = a.springDown;
                    em.AddComponent(id, spring);
                    break;
                }
                case 'C': {
                    EntityID id = MakeSprite(em, "checkpoint", tl,
                                             theme.dark ? a.torchUnlit : a.flagPole, kTileRect,
                                             Layer::kObjects);
                    em.AddComponent(id, CollisionComponent(Rect(8.f, 0.f, 48.f, 64.f), true));
                    CheckpointComponent checkpoint;
                    checkpoint.torch = theme.dark;
                    checkpoint.activeFrames = theme.dark ? a.torchLit : theme.flagFrames;
                    em.AddComponent(id, checkpoint);
                    if (theme.dark) AddLight(em, a, id, 300.f, {32.f, 20.f}, 260.f, cool, false);
                    break;
                }
                case 'D': {
                    EntityID top = MakeSprite(em, "door-top", tl - Point2D(0.f, kTileSize),
                                              a.doorLockedTop, kTileRect, Layer::kObjects);
                    EntityID id = MakeSprite(em, "door", tl, a.doorLockedBottom, kTileRect,
                                             Layer::kObjects);
                    em.AddComponent(id, CollisionComponent(Rect(14.f, 8.f, 36.f, 56.f), true));
                    DoorComponent door;
                    door.topPart = top;
                    door.openTop = a.doorTop;
                    door.openBottom = a.doorBottom;
                    em.AddComponent(id, door);
                    if (theme.dark) AddLight(em, a, id, 180.f, {32.f, 0.f}, 200.f, cool);
                    break;
                }
                case 'k':
                case 'g':
                case 'G':
                case '*':
                case 'h':
                case 'c': {
                    PickupComponent pickup;
                    SpriteID sprite = a.gems[gemColor];
                    Rect bounds(10.f, 10.f, 44.f, 44.f);
                    bool shine = true;
                    if (c == 'k') {
                        pickup.kind = PickupKind::kKey;
                        pickup.score = 100;
                        sprite = theme.key;
                        bounds = Rect(4.f, 4.f, 56.f, 56.f);
                    } else if (c == 'g') {
                        ++state.totalGems;
                    } else if (c == 'G') {
                        pickup.score = 50;
                        sprite = a.gems[1];
                        bounds = Rect(0.f, 0.f, 64.f, 64.f);
                        ++state.totalGems;
                    } else if (c == '*') {
                        pickup.kind = PickupKind::kStar;
                        pickup.score = 250;
                        sprite = a.star;
                        bounds = Rect(0.f, 0.f, 64.f, 64.f);
                        ++state.totalStars;
                    } else if (c == 'h') {
                        pickup.kind = PickupKind::kHeart;
                        pickup.score = 0;
                        sprite = a.heartPickup;
                        shine = false;
                    } else {
                        pickup.kind = PickupKind::kGlowCrystal;
                        pickup.score = 25;
                        sprite = a.crystal;
                        bounds = Rect(6.f, 6.f, 52.f, 52.f);
                    }
                    EntityID id = MakeSprite(em, "pickup", tl, sprite, bounds, Layer::kPickups);
                    SpriteComponent& s = em.GetComponent<SpriteComponent>(id);
                    if (shine) s.shader = shimmer;
                    BobComponent bob;
                    bob.baseY = bounds.topLeft.y;
                    bob.phase = static_cast<float>(x) * 0.7f;
                    em.AddComponent(id, bob);
                    em.AddComponent(id, CollisionComponent(Rect(12.f, 12.f, 40.f, 40.f), true));
                    em.AddComponent(id, pickup);
                    if (theme.dark && (c == 'c' || c == 'k' || c == '*')) {
                        AddLight(em, a, id, c == 'c' ? 190.f : 120.f, {32.f, 32.f}, 150.f, cool);
                    }
                    break;
                }
                case 't': {
                    EntityID id = MakeSprite(em, "torch", tl, a.torchLit[0], kTileRect, Layer::kObjects);
                    em.GetComponent<SpriteComponent>(id).PlayAnimation(a.torchLit, 0.3f);
                    if (theme.dark) AddLight(em, a, id, 260.f, {32.f, 20.f}, 240.f, cool);
                    break;
                }
                case 'd': {
                    if (theme.decor.empty()) break;
                    const std::size_t pick = static_cast<std::size_t>(x * 7 + y * 3) % theme.decor.size();
                    MakeSprite(em, "decor", tl, theme.decor[pick], kTileRect, Layer::kDecorBack);
                    break;
                }
                case 's':
                case 'x':
                case 'n':
                case 'm':
                case 'f':
                case 'b':
                case 'F':
                case 'o':
                case 'O':
                    if (c == 'F') {
                        EntityID water = MakeSprite(em, "liquid", tl, theme.lava ? a.lavaBody : a.waterBody,
                                                    kTileRect, Layer::kLiquid);
                        em.GetComponent<SpriteComponent>(water).shader = liquid;
                        em.AddComponent(water, CollisionComponent(kTileRect, true));
                        em.AddComponent(water, HazardComponent{true});
                    }
                    MakeEnemy(em, a, c, tl);
                    break;
                case 'P':
                    playerId = em.CreateEntity("player");
                    break;
                default:
                    if (c >= '1' && c <= '9') {
                        EntityID sign = MakeSprite(em, "sign", tl, a.sign, kTileRect, Layer::kDecorBack);
                        EntityID text = em.CreateEntity("sign-text");
                        TextComponent tc(data.signs.count(c) ? data.signs.at(c) : std::string("?"),
                                         24, Point2D(kWindowWidth * 0.5f, 84.f), TextAlign::kCenter);
                        tc.layer = Layer::kHud;
                        tc.outlineThickness = 3.f;
                        tc.outline = sf::Color(20, 20, 40);
                        tc.visible = false;
                        em.AddComponent(text, tc);
                        SignComponent signComponent;
                        signComponent.textEntity = text;
                        em.AddComponent(sign, signComponent);
                    }
                    break;
            }
            if (c == 'P') {
                const Point2D start = tl + Point2D(12.f, 4.f);
                em.AddComponent(playerId, LocationComponent(start));
                em.AddComponent(playerId, MovementComponent());
                em.AddComponent(playerId, GravityComponent({0.f, 2300.f}, 1100.f));
                CollisionComponent col(Rect(0.f, 0.f, 40.f, 60.f));
                col.reportContacts = true;
                em.AddComponent(playerId, col);
                SpriteComponent sprite(a.playerIdle[0], Rect(-28.f, -34.f, 96.f, 96.f), Layer::kPlayer);
                em.AddComponent(playerId, sprite);
                PlayerComponent player;
                player.checkpoint = start;
                em.AddComponent(playerId, player);
                if (theme.dark) {
                    AddLight(em, a, playerId, 300.f, {20.f, 26.f}, 300.f, warm);
                }
            }
        }
    }
    if (playerId == kNullEntity) {
        std::cerr << "Level '" << data.name << "' has no player start (P)\n";
        playerId = em.CreateEntity("player");
        em.AddComponent(playerId, LocationComponent(Point2D(64.f, 64.f)));
    }
    state.player = playerId;

    EntityID camera = em.CreateEntity("camera");
    CameraComponent cam;
    cam.target = playerId;
    cam.targetOffset = Point2D(20.f, 0.f);
    cam.deadZone = Point2D(40.f, 60.f);
    cam.followSpeed = 7.f;
    cam.bounds = state.worldRect;
    em.AddComponent(camera, cam);
    state.camera = camera;

    BuildBackground(scene, theme, state.worldRect.width, state.worldRect.height);

    if (theme.dark) {
        const Point2D size = scene.GetWindowManager().GetSceneSize();
        EntityID dark = MakeSprite(em, "darkness", Point2D(), a.white,
                                   Rect(0.f, 0.f, size.x, size.y), Layer::kDarkness);
        SpriteComponent& sprite = em.GetComponent<SpriteComponent>(dark);
        sprite.shader = lantern;
        sprite.color = sf::Color(6, 4, 18, lantern ? 255 : 150);
    }
}
}
