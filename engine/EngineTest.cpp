#include <iostream>
#include <memory>
#include <string>
#include <vector>

#include "CollisionComponent.h"
#include "EntityManager.h"
#include "InputManager.h"
#include "LocationComponent.h"
#include "MathUtil.h"
#include "SystemManager.h"

using namespace ECSEngine;

namespace {
int gFailures = 0;

void Check(bool condition, const std::string& what) {
    if (!condition) {
        std::cerr << "FAILED: " << what << "\n";
        ++gFailures;
    }
}

struct Health {
    int hp = 3;
};

using TestEntities = EntityManager<LocationComponent, Health, TileMapComponent>;

void TestEntityManager() {
    TestEntities em;
    EntityID a = em.CreateEntity("a");
    EntityID b = em.CreateEntity("b");
    Check(em.IsAlive(a) && em.IsAlive(b), "entities alive after creation");
    Check(em.GetEntityCount() == 2, "entity count");

    em.AddComponent(a, LocationComponent({1.f, 2.f}));
    em.AddComponent(a, Health{5});
    em.AddComponent(b, Health{7});
    Check(em.HasComponent<LocationComponent>(a), "a has location");
    Check(!em.HasComponent<LocationComponent>(b), "b has no location");
    Check(em.GetComponent<Health>(b).hp == 7, "component value stored");

    Health& ha = em.GetComponent<Health>(a);
    std::vector<EntityID> many;
    for (int i = 0; i < 1000; ++i) {
        EntityID e = em.CreateEntity("many");
        em.AddComponent(e, Health{i});
        many.push_back(e);
    }
    Check(&ha == &em.GetComponent<Health>(a) && ha.hp == 5, "references stable while growing");

    int visited = 0;
    em.ForEach<LocationComponent, Health>([&](EntityID id, LocationComponent&, Health& h) {
        ++visited;
        Check(id == a && h.hp == 5, "ForEach visits matching entity");
    });
    Check(visited == 1, "ForEach visits only entities with all components");

    em.RemoveEntity(a);
    Check(!em.IsAlive(a), "removed entity is not alive");
    Check(ha.hp == 5, "component memory kept until flush");
    em.FlushRemovals();
    EntityID c = em.CreateEntity("c");
    Check(EntityIndex(c) == EntityIndex(a), "slot recycled");
    Check(c != a && !em.IsAlive(a), "generation makes stale id dead");
    Check(!em.HasComponent<Health>(c), "recycled slot starts without components");
    Check(em.TryGetComponent<Health>(a) == nullptr, "TryGet on stale id returns nullptr");

    em.Clear();
    Check(em.GetEntityCount() == 0 && !em.IsAlive(b), "Clear removes everything");
}

struct CountingSystem : System<Health> {
    CountingSystem(std::vector<std::string>& log, std::string name, bool drawing, bool exitNow)
        : mLog(log), mName(std::move(name)), mDrawing(drawing), mExit(exitNow) {}
    tSystemReturn Run(EngineView<Health>*, SceneView<Health>*) override {
        mLog.push_back(mName);
        return mExit ? kExit : kContinue;
    }
    const std::string& GetName() const override { return mName; }
    bool RunsWhilePaused() const override { return mDrawing; }

    std::vector<std::string>& mLog;
    std::string mName;
    bool mDrawing, mExit;
};

void TestSystemManager() {
    std::vector<std::string> log;
    SystemManager<Health> sm;
    sm.AddSystem(std::make_unique<CountingSystem>(log, "update", false, false));
    sm.AddSystem(std::make_unique<CountingSystem>(log, "draw", true, false));
    Check(sm.Run(nullptr, nullptr) == kContinue, "systems continue");
    Check(log == std::vector<std::string>{"update", "draw"}, "systems run in insertion order");
    log.clear();
    Check(sm.Run(nullptr, nullptr, true) == kContinue && log == std::vector<std::string>{"draw"},
          "paused run only runs drawing systems");

    sm.AddSystem(std::make_unique<CountingSystem>(log, "exit", false, true));
    sm.AddSystem(std::make_unique<CountingSystem>(log, "after", false, false));
    log.clear();
    Check(sm.Run(nullptr, nullptr) == kExit, "exit propagates");
    Check(log.back() == "exit", "systems after an exit do not run");
}

void TestMath() {
    Rect r(0.f, 0.f, 10.f, 10.f);
    Check(r.Intersects(Rect(5.f, 5.f, 10.f, 10.f)), "overlapping rects intersect");
    Check(!r.Intersects(Rect(10.f, 0.f, 5.f, 5.f)), "touching rects do not intersect");
    Check(r.Contains({9.9f, 0.f}) && !r.Contains({10.f, 0.f}), "Contains is half open");
    Check(Approach(0.f, 10.f, 3.f) == 3.f && Approach(5.f, 0.f, 10.f) == 0.f, "Approach");

    TileMapComponent map(4, 3, 64.f);
    map.Set(1, 2, TileType::kSolid);
    Check(map.IsSolid(1, 2) && !map.IsSolid(0, 2), "tile map set/get");
    Check(map.IsSolid(-1, 0) && !map.IsSolid(0, 5), "outside: walls at sides, open below");
    Check(map.ToTileX(127.f) == 1 && map.ToTileX(-1.f) == -1, "world to tile");
}

void TestInput() {
    InputManager input;
    input.BeginFrame();
    input.SimulatePress(sf::Keyboard::Key::Space);
    Check(input.IsDown(sf::Keyboard::Key::Space) && input.WasPressed(sf::Keyboard::Key::Space),
          "press registers");
    input.BeginFrame();
    Check(input.IsDown(sf::Keyboard::Key::Space) && !input.WasPressed(sf::Keyboard::Key::Space),
          "pressed only for one frame");
    input.SimulateRelease(sf::Keyboard::Key::Space);
    Check(!input.IsDown(sf::Keyboard::Key::Space) && input.WasReleased(sf::Keyboard::Key::Space),
          "release registers");
    Check(!input.IsDown(sf::Keyboard::Key::Unknown), "unknown key is ignored");
}
}

int main() {
    TestEntityManager();
    TestSystemManager();
    TestMath();
    TestInput();
    if (gFailures == 0) {
        std::cout << "All engine tests passed\n";
        return 0;
    }
    std::cout << gFailures << " engine test(s) failed\n";
    return 1;
}
