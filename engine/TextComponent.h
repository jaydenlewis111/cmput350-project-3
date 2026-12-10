#pragma once

#include <string>
#include <utility>

#include "MathUtil.h"
#include <SFML/Graphics/Color.hpp>

namespace ECSEngine {
enum class TextAlign { kLeft, kCenter, kRight };

struct TextComponent {
    TextComponent() = default;
    TextComponent(std::string str, unsigned int characterSize, Point2D pos,
                  TextAlign alignment = TextAlign::kLeft)
        : text(std::move(str)), size(characterSize), position(pos), align(alignment) {}

    std::string text;
    std::string font = "default";
    unsigned int size = 32;
    Point2D position;
    TextAlign align = TextAlign::kLeft;
    sf::Color fill = sf::Color::White;
    sf::Color outline = sf::Color::Black;
    float outlineThickness = 0.f;
    bool screenSpace = true;
    bool visible = true;
    int layer = 0;
};
}
