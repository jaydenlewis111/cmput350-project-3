#pragma once

#include <algorithm>
#include <cmath>
#include <functional>
#include <map>
#include <string>
#include <vector>

#include "EngineView.h"
#include "LocationComponent.h"
#include "MathUtil.h"
#include "Scene.h"
#include "SpriteComponent.h"
#include "SpriteManager.h"
#include "SystemManager.h"
#include <SFML/Graphics.hpp>

namespace ECSEngine {
template <typename... Components>
class SpriteSystem : public System<Components...> {
public:
    struct LayerConfig {
        Point2D parallax{1.f, 1.f};
        bool screenSpace = false;
    };

    const std::string& GetName() const override {
        static std::string name("SpriteSystem");
        return name;
    }
    bool RunsWhilePaused() const override { return true; }

    void SetLayerParallax(int layer, Point2D factor) { mLayers[layer].parallax = factor; }
    void SetLayerScreenSpace(int layer, bool screenSpace = true) {
        mLayers[layer].screenSpace = screenSpace;
    }

    std::size_t GetLastDrawCalls() const { return mDrawCalls; }

    tSystemReturn Run(EngineView<Components...>* engine,
                      SceneView<Components...>* scene) override {
        auto& em = scene->GetEntityManager();
        WindowManager& wm = scene->GetWindowManager();
        SpriteManager& sprites = engine->GetSpriteManager();
        sf::RenderWindow& window = wm.GetRenderWindow();
        const float dt = scene->IsPaused() ? 0.f : engine->GetDeltaTime();

        scene->GetShaderManager().SetStandardUniforms(scene->GetTime());
        const sf::Texture& texture = sprites.GetTexture();

        mItems.clear();
        auto& spriteStore = em.template GetComponentStorage<SpriteComponent>();
        auto& locationStore = em.template GetComponentStorage<LocationComponent>();
        const std::size_t slots = em.GetSlotCount();
        for (std::size_t i = 0; i < slots; ++i) {
            if (!spriteStore.Has(i) || em.GetEntityAt(i) == kNullEntity) continue;
            SpriteComponent& sprite = spriteStore.Get(i);
            Animate(sprite, dt);
            if (!sprite.visible || sprite.color.a == 0) continue;
            Rect rect = sprite.bounds;
            if (locationStore.Has(i)) rect = rect.Offset(locationStore.Get(i).loc);
            mItems.push_back({sprite.layer, sprite.shader, sprite.additive, i, rect});
        }
        std::stable_sort(mItems.begin(), mItems.end(), [](const Item& a, const Item& b) {
            if (a.layer != b.layer) return a.layer < b.layer;
            if (a.shader != b.shader) return std::less<const sf::Shader*>()(a.shader, b.shader);
            return a.additive < b.additive;
        });

        mDrawCalls = 0;
        std::size_t start = 0;
        while (start < mItems.size()) {
            std::size_t end = start + 1;
            while (end < mItems.size() && mItems[end].layer == mItems[start].layer &&
                   mItems[end].shader == mItems[start].shader &&
                   mItems[end].additive == mItems[start].additive) {
                ++end;
            }
            DrawBatch(window, wm, sprites, texture, spriteStore, start, end);
            start = end;
        }
        window.setView(wm.GetSceneView());
        return kContinue;
    }

private:
    struct Item {
        int layer;
        const sf::Shader* shader;
        bool additive;
        std::size_t index;
        Rect rect;
    };

    static void Animate(SpriteComponent& sprite, float dt) {
        if (sprite.frames.empty()) return;
        if (sprite.frameIndex >= sprite.frames.size()) sprite.frameIndex = 0;
        if (sprite.animating && sprite.frameTime > 0.f) {
            sprite.frameTimer += dt;
            while (sprite.frameTimer >= sprite.frameTime) {
                sprite.frameTimer -= sprite.frameTime;
                if (sprite.frameIndex + 1 < sprite.frames.size()) {
                    ++sprite.frameIndex;
                } else if (sprite.loop) {
                    sprite.frameIndex = 0;
                } else {
                    sprite.animating = false;
                    sprite.frameTimer = 0.f;
                    break;
                }
            }
        }
        sprite.sprite = sprite.frames[sprite.frameIndex];
    }

    LayerConfig GetLayer(int layer) const {
        auto it = mLayers.find(layer);
        return it == mLayers.end() ? LayerConfig() : it->second;
    }

    template <typename Store>
    void DrawBatch(sf::RenderWindow& window, const WindowManager& wm, const SpriteManager& sprites,
                   const sf::Texture& texture, Store& spriteStore, std::size_t start,
                   std::size_t end) {
        const Item& first = mItems[start];
        const LayerConfig layer = GetLayer(first.layer);
        const sf::View view = layer.screenSpace ? wm.GetSceneView() : wm.GetWorldView(layer.parallax);
        const Rect visible(view.getCenter().x - view.getSize().x * 0.5f,
                           view.getCenter().y - view.getSize().y * 0.5f, view.getSize().x,
                           view.getSize().y);

        mVertices.clear();
        for (std::size_t i = start; i < end; ++i) {
            const Item& item = mItems[i];
            const SpriteComponent& sprite = spriteStore.Get(item.index);
            Rect cull = item.rect;
            if (sprite.rotation != 0.f) cull = cull.Expanded(std::max(cull.width, cull.height));
            if (!cull.Intersects(visible)) continue;
            AppendQuad(sprite, item.rect, sprites.GetTextureRect(sprite.sprite));
        }
        if (mVertices.empty()) return;

        sf::RenderStates states;
        states.texture = &texture;
        states.shader = first.shader;
        states.blendMode = first.additive ? sf::BlendAdd : sf::BlendAlpha;
        window.setView(view);
        window.draw(mVertices.data(), mVertices.size(), sf::PrimitiveType::Triangles, states);
        ++mDrawCalls;
    }

    void AppendQuad(const SpriteComponent& sprite, const Rect& rect, const sf::IntRect& tex) {
        float u0 = static_cast<float>(tex.position.x);
        float v0 = static_cast<float>(tex.position.y);
        float u1 = u0 + static_cast<float>(tex.size.x);
        float v1 = v0 + static_cast<float>(tex.size.y);
        if (sprite.flipX) std::swap(u0, u1);
        if (sprite.flipY) std::swap(v0, v1);

        sf::Vector2f corners[4] = {{rect.Left(), rect.Top()},
                                   {rect.Right(), rect.Top()},
                                   {rect.Right(), rect.Bottom()},
                                   {rect.Left(), rect.Bottom()}};
        if (sprite.rotation != 0.f) {
            const Point2D c = rect.Center();
            const float rad = sprite.rotation * kPi / 180.f;
            const float cs = std::cos(rad), sn = std::sin(rad);
            for (sf::Vector2f& p : corners) {
                const float dx = p.x - c.x, dy = p.y - c.y;
                p = {c.x + dx * cs - dy * sn, c.y + dx * sn + dy * cs};
            }
        }
        const sf::Vector2f uv[4] = {{u0, v0}, {u1, v0}, {u1, v1}, {u0, v1}};
        static const int kOrder[6] = {0, 1, 2, 0, 2, 3};
        for (int k : kOrder) mVertices.push_back(sf::Vertex{corners[k], sprite.color, uv[k]});
    }

    std::map<int, LayerConfig> mLayers;
    std::vector<Item> mItems;
    std::vector<sf::Vertex> mVertices;
    std::size_t mDrawCalls = 0;
};
}
