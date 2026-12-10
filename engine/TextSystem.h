#pragma once

#include <algorithm>
#include <string>
#include <vector>

#include "EngineView.h"
#include "LocationComponent.h"
#include "Scene.h"
#include "SystemManager.h"
#include "TextComponent.h"
#include <SFML/Graphics.hpp>

namespace ECSEngine {
template <typename... Components>
class TextSystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static std::string name("TextSystem");
        return name;
    }
    bool RunsWhilePaused() const override { return true; }

    tSystemReturn Run(EngineView<Components...>* engine,
                      SceneView<Components...>* scene) override {
        auto& em = scene->GetEntityManager();
        WindowManager& wm = scene->GetWindowManager();
        sf::RenderWindow& window = wm.GetRenderWindow();

        mItems.clear();
        em.template ForEach<TextComponent>([&](EntityID id, TextComponent& text) {
            if (!text.visible || text.text.empty()) return;
            Point2D pos = text.position;
            if (auto* loc = em.template TryGetComponent<LocationComponent>(id)) pos += loc->loc;
            mItems.push_back({&text, pos});
        });
        std::stable_sort(mItems.begin(), mItems.end(), [](const Item& a, const Item& b) {
            return a.text->layer < b.text->layer;
        });

        const sf::View sceneView = wm.GetSceneView();
        const sf::View worldView = wm.GetWorldView();
        for (const Item& item : mItems) {
            const TextComponent& tc = *item.text;
            const sf::Font* font = engine->GetFontManager().GetFont(tc.font);
            if (!font) continue;
            sf::Text text(*font, sf::String::fromUtf8(tc.text.begin(), tc.text.end()), tc.size);
            text.setFillColor(tc.fill);
            text.setOutlineColor(tc.outline);
            text.setOutlineThickness(tc.outlineThickness);
            const sf::FloatRect bounds = text.getLocalBounds();
            float originX = bounds.position.x;
            if (tc.align == TextAlign::kCenter) originX += bounds.size.x * 0.5f;
            if (tc.align == TextAlign::kRight) originX += bounds.size.x;
            text.setOrigin({std::round(originX), 0.f});
            text.setPosition({std::round(item.position.x), std::round(item.position.y)});
            window.setView(tc.screenSpace ? sceneView : worldView);
            window.draw(text);
        }
        return kContinue;
    }

private:
    struct Item {
        const TextComponent* text;
        Point2D position;
    };
    std::vector<Item> mItems;
};
}
