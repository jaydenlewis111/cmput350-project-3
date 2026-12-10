#pragma once

#include <memory>
#include <string>

#include "EngineView.h"
#include "EntityManager.h"
#include "ShaderManager.h"
#include "SystemManager.h"
#include "WindowManager.h"
#include <SFML/Graphics/Color.hpp>

namespace ECSEngine {
enum tSceneReturn { kSceneContinue, kSceneDone };

template <typename... Components>
// A scene owns its entities, systems, shaders and camera; window, sprites, sounds, fonts and
// input are shared through the engine. Its managers live exactly as long as the scene.
// Transparent: scenes below are drawn too. PausesBelow: scenes below only run their
// RunsWhilePaused() systems.
class SceneView {
public:
    virtual ~SceneView() = default;

    virtual EntityManager<Components...>& GetEntityManager() = 0;
    virtual WindowManager& GetWindowManager() = 0;
    virtual SystemManager<Components...>& GetSystemManager() = 0;
    virtual ShaderManager& GetShaderManager() = 0;

    [[nodiscard]] virtual tSceneReturn DoOneFrame(EngineView<Components...>* engine,
                                                  bool paused = false) = 0;

    virtual const std::string& GetName() const = 0;
    virtual void SetName(const std::string& name) = 0;

    virtual bool IsTransparent() const = 0;
    virtual void SetTransparent(bool transparent) = 0;
    virtual bool PausesBelow() const = 0;
    virtual void SetPausesBelow(bool pauses) = 0;
    virtual sf::Color GetBackdrop() const = 0;
    virtual void SetBackdrop(sf::Color color) = 0;

    virtual void SetSceneRect(const Rect& normalizedRect) = 0;

    virtual bool IsPaused() const = 0;
    virtual float GetTime() const = 0;

    virtual void Close() = 0;
    virtual bool IsClosed() const = 0;
};

template <typename... Components>
class ECSEngine;

template <typename... Components>
class ECSScene : public SceneView<Components...> {
public:
    EntityManager<Components...>& GetEntityManager() override { return mEntityManager; }
    WindowManager& GetWindowManager() override { return mWindowManager; }
    SystemManager<Components...>& GetSystemManager() override { return mSystemManager; }
    ShaderManager& GetShaderManager() override { return mShaderManager; }

    [[nodiscard]] tSceneReturn DoOneFrame(EngineView<Components...>* engine,
                                          bool paused = false) override {
        mPaused = paused;
        if (!paused) mTime += engine->GetDeltaTime();
        if (mSystemManager.Run(engine, this, paused) == kExit) mClosed = true;
        mEntityManager.FlushRemovals();
        return mClosed ? kSceneDone : kSceneContinue;
    }

    const std::string& GetName() const override { return mName; }
    void SetName(const std::string& name) override { mName = name; }

    bool IsTransparent() const override { return mTransparent; }
    void SetTransparent(bool transparent) override { mTransparent = transparent; }
    bool PausesBelow() const override { return mPausesBelow; }
    void SetPausesBelow(bool pauses) override { mPausesBelow = pauses; }
    sf::Color GetBackdrop() const override { return mBackdrop; }
    void SetBackdrop(sf::Color color) override { mBackdrop = color; }

    void SetSceneRect(const Rect& normalizedRect) override {
        mWindowManager.SetSceneRect(normalizedRect);
    }

    bool IsPaused() const override { return mPaused; }
    float GetTime() const override { return mTime; }

    void Close() override { mClosed = true; }
    bool IsClosed() const override { return mClosed; }

private:
    template <typename... T>
    friend class ECSEngine;

    explicit ECSScene(WindowManager& windowManager) : mWindowManager(windowManager.GetWindow()) {}

    // Declaration order: systems are destroyed before the entities and shaders they use.
    WindowManager mWindowManager;
    ShaderManager mShaderManager;
    EntityManager<Components...> mEntityManager;
    SystemManager<Components...> mSystemManager;

    std::string mName = "scene";
    sf::Color mBackdrop = sf::Color::Transparent;
    float mTime = 0.f;
    bool mTransparent = false;
    bool mPausesBelow = true;
    bool mPaused = false;
    bool mClosed = false;
};
}
