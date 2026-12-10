#pragma once

#include <memory>
#include <string>

#include "FontManager.h"
#include "InputManager.h"
#include "SoundManager.h"
#include "SpriteManager.h"
#include "WindowManager.h"

namespace ECSEngine {
template <typename... Components>
class SceneView;

template <typename... Components>
// Managers returned here are owned by the engine and valid until it is destroyed.
// AddScene/PopScene/Quit take effect at the end of the current frame.
class EngineView {
public:
    virtual ~EngineView() = default;

    virtual SoundManager& GetSoundManager() = 0;
    virtual SpriteManager& GetSpriteManager() = 0;
    virtual FontManager& GetFontManager() = 0;
    virtual InputManager& GetInputManager() = 0;
    virtual WindowManager& GetWindowManager() = 0;

    virtual std::shared_ptr<SceneView<Components...>> GetScene() = 0;
    virtual std::shared_ptr<SceneView<Components...>> MakeScene() = 0;
    virtual void AddScene(std::shared_ptr<SceneView<Components...>> scene) = 0;
    virtual void PopScene() = 0;
    virtual void Quit() = 0;

    virtual float GetDeltaTime() const = 0;
    virtual double GetTime() const = 0;
    virtual unsigned long GetFrameCount() const = 0;
    virtual bool HasFocus() const = 0;

    virtual void RequestScreenshot(const std::string& path) = 0;
};
}
