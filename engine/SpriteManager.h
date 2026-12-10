#pragma once

#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include "MathUtil.h"
#include <SFML/Graphics/Image.hpp>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Texture.hpp>

namespace ECSEngine {
using SpriteID = std::size_t;

// Packs every sprite into one atlas texture. GetTexture()/GetSprite() references stay valid
// for the manager's lifetime; new pixels are uploaded lazily on the next GetTexture().
class SpriteManager {
public:
    static constexpr unsigned kAtlasSize = 2048;
    static constexpr unsigned kPadding = 2;
    static constexpr SpriteID kWhiteSprite = 0;

    SpriteManager();
    ~SpriteManager() = default;
    SpriteManager(const SpriteManager&) = delete;
    SpriteManager& operator=(const SpriteManager&) = delete;

    [[nodiscard]] SpriteID RegisterTexture(const std::string& texturePath, const Rect& sourceRect);

    [[nodiscard]] SpriteID RegisterImage(const std::string& name, const sf::Image& image);

    void SetColorKey(const std::string& texturePath, sf::Color key);

    sf::Sprite& GetSprite(SpriteID id);
    const sf::IntRect& GetTextureRect(SpriteID id) const { return mRects.at(id); }
    Point2D GetSpriteSize(SpriteID id) const;
    std::size_t GetSpriteCount() const { return mRects.size(); }

    sf::Texture& GetTexture();

    void ClearImageCache() { mImageCache.clear(); }

    bool SaveAtlas(const std::string& path) const;

private:
    SpriteID AddRegion(const sf::Image& source, const sf::IntRect& rect);
    const sf::Image* LoadImage(const std::string& path);

    // Shelf packing: current row top, lowest pixel used by the row, next free x.
    int mRowMinY, mRowMaxY, mColMinX;
    sf::Image mAtlasImage;
    sf::Texture mTexture;
    bool mDirty = true;
    std::unordered_map<std::string, SpriteID> mSpriteMap;
    std::unordered_map<std::string, sf::Image> mImageCache;
    std::unordered_map<std::string, sf::Color> mColorKeys;
    std::vector<sf::Sprite> mSprites;
    std::vector<sf::IntRect> mRects;
};
}
