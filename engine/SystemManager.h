#pragma once

#include <iostream>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace ECSEngine {
enum tSystemReturn { kContinue, kExit };

template <typename... Components>
class EngineView;
template <typename... Components>
class SceneView;

template <typename... Components>
class System {
public:
    virtual ~System() = default;

    virtual tSystemReturn Run(EngineView<Components...>* engine,
                              SceneView<Components...>* scene) = 0;
    virtual const std::string& GetName() const = 0;

    // Drawing systems return true so paused scenes stay visible.
    virtual bool RunsWhilePaused() const { return false; }
};

template <typename... Components>
class SystemManager {
public:
    SystemManager() = default;
    SystemManager(const SystemManager&) = delete;
    SystemManager& operator=(const SystemManager&) = delete;

    tSystemReturn Run(EngineView<Components...>* engine, SceneView<Components...>* scene,
                      bool paused = false) {
        for (auto& system : mSystems) {
            if (paused && !system->RunsWhilePaused()) continue;
            if (system->Run(engine, scene) == kExit) {
                return kExit;
            }
        }
        return kContinue;
    }

    template <typename T>
    T* AddSystem(std::unique_ptr<T>&& system) {
        T* raw = system.get();
        mSystems.push_back(std::move(system));
        return raw;
    }

    void ClearSystems() { mSystems.clear(); }

    std::size_t GetSystemCount() const { return mSystems.size(); }

private:
    std::vector<std::unique_ptr<System<Components...>>> mSystems;
};
}
