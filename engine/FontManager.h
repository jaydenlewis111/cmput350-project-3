#pragma once

#include <string>
#include <unordered_map>

#include <SFML/Graphics/Font.hpp>

namespace ECSEngine {
class FontManager {
public:
    FontManager() = default;
    FontManager(const FontManager&) = delete;
    FontManager& operator=(const FontManager&) = delete;

    bool RegisterFont(const std::string& fontPath, const std::string& fontName);
    // Valid for the manager's lifetime; nullptr if the font is unknown.
    const sf::Font* GetFont(const std::string& fontName) const;

private:
    std::unordered_map<std::string, sf::Font> mFonts;
};
}
