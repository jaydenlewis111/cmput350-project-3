#include "FontManager.h"

#include <iostream>

namespace ECSEngine {
bool FontManager::RegisterFont(const std::string& fontPath, const std::string& fontName) {
    sf::Font font;
    if (!font.openFromFile(fontPath)) {
        std::cerr << "FontManager: unable to load " << fontPath << "\n";
        return false;
    }
    mFonts.insert_or_assign(fontName, std::move(font));
    return true;
}

const sf::Font* FontManager::GetFont(const std::string& fontName) const {
    auto it = mFonts.find(fontName);
    return it == mFonts.end() ? nullptr : &it->second;
}
}
