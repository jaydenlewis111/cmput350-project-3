#pragma once

#include <vector>

#include "MathUtil.h"
#include "SpriteManager.h"
#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/Shader.hpp>

namespace ECSEngine {
struct SpriteComponent {
    SpriteComponent() = default;
    SpriteComponent(SpriteID id, Rect rect, int layerIndex = 0)
        : sprite(id), bounds(rect), layer(layerIndex) {}

    void PlayAnimation(const std::vector<SpriteID>& clip, float secondsPerFrame,
                       bool looping = true) {
        frameTime = secondsPerFrame;
        loop = looping;
        if (frames == clip) {
            if (!animating && looping) animating = true;
            return;
        }
        frames = clip;
        frameIndex = 0;
        frameTimer = 0.f;
        animating = true;
        if (!frames.empty()) sprite = frames[0];
    }
    void StopAnimation() {
        frames.clear();
        animating = false;
    }
    bool AnimationFinished() const { return !frames.empty() && !animating; }

    SpriteID sprite = SpriteManager::kWhiteSprite;
    Rect bounds;
    int layer = 0;
    sf::Shader* shader = nullptr;
    sf::Color color = sf::Color::White;
    float rotation = 0.f;
    bool flipX = false;
    bool flipY = false;
    bool visible = true;
    bool additive = false;

    std::vector<SpriteID> frames;
    float frameTime = 0.1f;
    float frameTimer = 0.f;
    std::size_t frameIndex = 0;
    bool loop = true;
    bool animating = false;
};
}
