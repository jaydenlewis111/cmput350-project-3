#include "SpriteManager.h"

#include <iostream>
#include <sstream>

namespace ECSEngine {
SpriteManager::SpriteManager()
    : mRowMinY(0),
      mRowMaxY(0),
      mColMinX(0),
      mAtlasImage(sf::Vector2u(kAtlasSize, kAtlasSize), sf::Color::Transparent) {
    if (!mTexture.resize({kAtlasSize, kAtlasSize})) {
        std::cerr << "SpriteManager: unable to create " << kAtlasSize << "x" << kAtlasSize
                  << " atlas texture\n";
    }
    mTexture.setSmooth(false);

    sf::Image white(sf::Vector2u(8, 8), sf::Color::White);
    [[maybe_unused]] SpriteID id = AddRegion(white, sf::IntRect({0, 0}, {8, 8}));
}

void SpriteManager::SetColorKey(const std::string& texturePath, sf::Color key) {
    mColorKeys[texturePath] = key;
}

const sf::Image* SpriteManager::LoadImage(const std::string& path) {
    auto it = mImageCache.find(path);
    if (it != mImageCache.end()) return &it->second;

    sf::Image image;
    if (!image.loadFromFile(path)) {
        std::cerr << "SpriteManager: unable to load image " << path << "\n";
        return nullptr;
    }
    auto key = mColorKeys.find(path);
    if (key != mColorKeys.end()) image.createMaskFromColor(key->second);
    return &mImageCache.emplace(path, std::move(image)).first->second;
}

SpriteID SpriteManager::RegisterTexture(const std::string& texturePath, const Rect& sourceRect) {
    std::ostringstream keyStream;
    keyStream << texturePath << '|' << sourceRect.topLeft.x << ',' << sourceRect.topLeft.y << ','
              << sourceRect.width << ',' << sourceRect.height;
    const std::string key = keyStream.str();
    auto found = mSpriteMap.find(key);
    if (found != mSpriteMap.end()) return found->second;

    const sf::Image* image = LoadImage(texturePath);
    if (!image) return kWhiteSprite;

    sf::IntRect rect({static_cast<int>(sourceRect.topLeft.x), static_cast<int>(sourceRect.topLeft.y)},
                     {static_cast<int>(sourceRect.width), static_cast<int>(sourceRect.height)});
    if (rect.size.x <= 0 || rect.size.y <= 0) {
        rect = sf::IntRect({0, 0}, sf::Vector2i(image->getSize()));
    }
    const sf::Vector2i imageSize(image->getSize());
    if (rect.position.x < 0 || rect.position.y < 0 || rect.position.x + rect.size.x > imageSize.x ||
        rect.position.y + rect.size.y > imageSize.y) {
        std::cerr << "SpriteManager: source rect " << sourceRect << " outside of " << texturePath
                  << "\n";
        return kWhiteSprite;
    }

    SpriteID id = AddRegion(*image, rect);
    mSpriteMap.emplace(key, id);
    return id;
}

SpriteID SpriteManager::RegisterImage(const std::string& name, const sf::Image& image) {
    const std::string key = "image:" + name;
    auto found = mSpriteMap.find(key);
    if (found != mSpriteMap.end()) return found->second;
    if (image.getSize().x == 0 || image.getSize().y == 0) return kWhiteSprite;
    SpriteID id = AddRegion(image, sf::IntRect({0, 0}, sf::Vector2i(image.getSize())));
    mSpriteMap.emplace(key, id);
    return id;
}

SpriteID SpriteManager::AddRegion(const sf::Image& source, const sf::IntRect& rect) {
    const int pad = static_cast<int>(kPadding);
    const int atlas = static_cast<int>(kAtlasSize);
    const int w = rect.size.x, h = rect.size.y;

    if (mColMinX + w + 2 * pad > atlas) {
        mRowMinY = mRowMaxY;
        mColMinX = 0;
    }
    if (mRowMinY + h + 2 * pad > atlas || w + 2 * pad > atlas) {
        std::cerr << "SpriteManager: atlas is full, cannot add " << w << "x" << h << " sprite\n";
        return kWhiteSprite;
    }
    const int dstX = mColMinX + pad;
    const int dstY = mRowMinY + pad;
    mColMinX += w + 2 * pad;
    mRowMaxY = std::max(mRowMaxY, mRowMinY + h + 2 * pad);

    for (int y = -pad; y < h + pad; ++y) {
        const int sy = rect.position.y + Clamp(y, 0, h - 1);
        for (int x = -pad; x < w + pad; ++x) {
            const int sx = rect.position.x + Clamp(x, 0, w - 1);
            mAtlasImage.setPixel(sf::Vector2u(static_cast<unsigned>(dstX + x),
                                              static_cast<unsigned>(dstY + y)),
                                 source.getPixel(sf::Vector2u(static_cast<unsigned>(sx),
                                                              static_cast<unsigned>(sy))));
        }
    }

    sf::IntRect atlasRect({dstX, dstY}, {w, h});
    mRects.push_back(atlasRect);
    mSprites.emplace_back(mTexture, atlasRect);
    mDirty = true;
    return mRects.size() - 1;
}

sf::Sprite& SpriteManager::GetSprite(SpriteID id) {
    if (id >= mSprites.size()) id = kWhiteSprite;
    GetTexture();
    return mSprites[id];
}

Point2D SpriteManager::GetSpriteSize(SpriteID id) const {
    const sf::IntRect& r = mRects.at(id);
    return Point2D(static_cast<float>(r.size.x), static_cast<float>(r.size.y));
}

sf::Texture& SpriteManager::GetTexture() {
    if (mDirty) {
        mTexture.update(mAtlasImage);
        mDirty = false;
    }
    return mTexture;
}

bool SpriteManager::SaveAtlas(const std::string& path) const { return mAtlasImage.saveToFile(path); }
}
