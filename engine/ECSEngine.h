#pragma once

#include <algorithm>
#include <functional>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

#include "EngineView.h"
#include "Scene.h"
#include <SFML/Graphics.hpp>
#include <SFML/Window.hpp>

namespace ECSEngine {
template <typename... Components>
class ECSEngine : public EngineView<Components...> {
public:
    using Scene = SceneView<Components...>;
    using ScenePtr = std::shared_ptr<Scene>;
    using FrameHook = std::function<void(ECSEngine&)>;

    ECSEngine(unsigned int width, unsigned int height, const std::string& name,
              const std::vector<ScenePtr>& initialScenes = {})
        : mWindowManager(width, height, name) {
        for (const ScenePtr& scene : initialScenes) mScenes.push_back(scene);
    }
    ~ECSEngine() override {
        mPending.clear();
        mScenes.clear();
    }
    ECSEngine(const ECSEngine&) = delete;
    ECSEngine& operator=(const ECSEngine&) = delete;

    void Run();

    SoundManager& GetSoundManager() override { return mSoundManager; }
    SpriteManager& GetSpriteManager() override { return mSpriteManager; }
    FontManager& GetFontManager() override { return mFontManager; }
    InputManager& GetInputManager() override { return mInputManager; }
    WindowManager& GetWindowManager() override { return mWindowManager; }

    ScenePtr GetScene() override { return mScenes.empty() ? nullptr : mScenes.back(); }
    ScenePtr MakeScene() override {
        auto ptr = new ECSScene<Components...>(mWindowManager);
        return std::shared_ptr<ECSScene<Components...>>(ptr);
    }
    void AddScene(ScenePtr scene) override {
        if (scene) mPending.push_back(std::move(scene));
    }
    void PopScene() override {
        for (auto it = mScenes.rbegin(); it != mScenes.rend(); ++it) {
            if (!(*it)->IsClosed()) {
                (*it)->Close();
                return;
            }
        }
    }
    void Quit() override { mQuit = true; }

    float GetDeltaTime() const override { return mDeltaTime; }
    double GetTime() const override { return mTime; }
    unsigned long GetFrameCount() const override { return mFrameCount; }
    bool HasFocus() const override { return mHasFocus; }
    void RequestScreenshot(const std::string& path) override { mScreenshotPath = path; }

    std::size_t GetSceneCount() const { return mScenes.size(); }
    void SetFrameHook(FrameHook hook) { mFrameHook = std::move(hook); }
    void SetFrameLimit(unsigned long frames) { mFrameLimit = frames; }

private:
    void ProcessEvents();
    void DrawScenes();
    void ApplySceneChanges();
    void SaveScreenshot();

    // Declaration order: the window (OpenGL context) is created first and destroyed last.
    WindowManager mWindowManager;
    SpriteManager mSpriteManager;
    SoundManager mSoundManager;
    FontManager mFontManager;
    InputManager mInputManager;

    std::vector<ScenePtr> mScenes;
    std::vector<ScenePtr> mPending;

    FrameHook mFrameHook;
    std::string mScreenshotPath;
    float mDeltaTime = 0.f;
    double mTime = 0.0;
    unsigned long mFrameCount = 0;
    unsigned long mFrameLimit = 0;
    bool mQuit = false;
    bool mHasFocus = true;
};

template <typename... Components>
void ECSEngine<Components...>::Run() {
    sf::RenderWindow& window = mWindowManager.GetRenderWindow();
    window.setFramerateLimit(60);
    window.setKeyRepeatEnabled(false);

    ApplySceneChanges();
    sf::Clock clock;
    while (!mQuit && window.isOpen() && !mScenes.empty()) {
        mDeltaTime = std::min(clock.restart().asSeconds(), 1.f / 30.f);
        mTime += mDeltaTime;

        ProcessEvents();
        if (mFrameHook) mFrameHook(*this);
        if (mQuit) break;

        DrawScenes();
        if (!mScreenshotPath.empty()) SaveScreenshot();
        window.display();

        ApplySceneChanges();
        ++mFrameCount;
        if (mFrameLimit != 0 && mFrameCount >= mFrameLimit) mQuit = true;
    }
}

template <typename... Components>
void ECSEngine<Components...>::ProcessEvents() {
    sf::RenderWindow& window = mWindowManager.GetRenderWindow();
    mInputManager.BeginFrame();
    while (const std::optional<sf::Event> event = window.pollEvent()) {
        if (event->is<sf::Event::Closed>()) {
            mQuit = true;
        } else if (event->is<sf::Event::FocusLost>()) {
            mHasFocus = false;
        } else if (event->is<sf::Event::FocusGained>()) {
            mHasFocus = true;
        }
        mInputManager.HandleEvent(*event);
    }
}

template <typename... Components>
void ECSEngine<Components...>::DrawScenes() {
    sf::RenderWindow& window = mWindowManager.GetRenderWindow();
    window.setView(mWindowManager.GetWindowView());
    window.clear(sf::Color::Black);
    if (mScenes.empty()) return;

    std::size_t bottom = mScenes.size() - 1;
    while (bottom > 0 && mScenes[bottom]->IsTransparent()) --bottom;

    for (std::size_t i = bottom; i < mScenes.size(); ++i) {
        ScenePtr scene = mScenes[i];
        if (scene->IsClosed()) continue;

        bool paused = false;
        for (std::size_t j = i + 1; j < mScenes.size(); ++j) {
            if (!mScenes[j]->IsClosed() && mScenes[j]->PausesBelow()) paused = true;
        }

        const sf::Color backdrop = scene->GetBackdrop();
        if (i > bottom && backdrop.a > 0) {
            window.setView(mWindowManager.GetWindowView());
            const Rect bounds = mWindowManager.GetWindowBounds();
            sf::RectangleShape shade({bounds.width, bounds.height});
            shade.setFillColor(backdrop);
            window.draw(shade);
        }

        if (scene->DoOneFrame(this, paused) == kSceneDone) scene->Close();
    }
    window.setView(mWindowManager.GetWindowView());
}

template <typename... Components>
void ECSEngine<Components...>::ApplySceneChanges() {
    mScenes.erase(std::remove_if(mScenes.begin(), mScenes.end(),
                                 [](const ScenePtr& s) { return s->IsClosed(); }),
                  mScenes.end());
    for (ScenePtr& scene : mPending) mScenes.push_back(std::move(scene));
    mPending.clear();
}

template <typename... Components>
void ECSEngine<Components...>::SaveScreenshot() {
    sf::RenderWindow& window = mWindowManager.GetRenderWindow();
    sf::Texture texture;
    if (texture.resize(window.getSize())) {
        texture.update(window);
        if (texture.copyToImage().saveToFile(mScreenshotPath)) {
            std::cout << "Saved screenshot " << mScreenshotPath << "\n";
        }
    }
    mScreenshotPath.clear();
}
}
