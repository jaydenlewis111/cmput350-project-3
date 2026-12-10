#include "Assets.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>

namespace Starhopper {
namespace {
class SheetLoader {
public:
    SheetLoader(ECSEngine::SpriteManager& sprites, const std::string& path)
        : mTiles(path + "spritesheet-tiles-default.png"),
          mEnemies(path + "spritesheet-enemies-default.png"),
          mCharacters(path + "spritesheet-characters-default.png"),
          mBackgrounds(path + "spritesheet-backgrounds-default.png"),
          mSprites(sprites) {}

    SpriteID Tile(int col, int row) { return Cell(mTiles, 64, col, row); }
    SpriteID Enemy(int col, int row) { return Cell(mEnemies, 64, col, row); }
    SpriteID Character(int col, int row) { return Cell(mCharacters, 128, col, row); }
    SpriteID Background(int col, int row) { return Cell(mBackgrounds, 256, col, row); }

    SpriteID TileIndex(int index) { return Tile(index / 18, index % 18); }

    TerrainSet Terrain(int firstTile) {
        static constexpr int kOffsets[16] = {
            23,
            20,
            26,
            14,
            22,
            19,
            25,
            12,
            21,
            18,
            24,
            8,
            1,
            0,
            2,
            27,
        };
        TerrainSet t;
        for (int i = 0; i < 16; ++i) t.byExposed[i] = TileIndex(firstTile + kOffsets[i]);
        t.platformRight = TileIndex(firstTile + 13);
        t.platformMiddle = TileIndex(firstTile + 14);
        t.platformLeft = TileIndex(firstTile + 15);
        t.platformSingle = TileIndex(firstTile + 17);
        return t;
    }

    const std::string mTiles;
    const std::string mEnemies;
    const std::string mCharacters;
    const std::string mBackgrounds;

private:
    SpriteID Cell(const std::string& file, int size, int col, int row) {
        const float s = static_cast<float>(size);
        return mSprites.RegisterTexture(file, Rect(static_cast<float>(col) * s,
                                                   static_cast<float>(row) * s, s, s));
    }

    ECSEngine::SpriteManager& mSprites;
};

sf::Color Multiply(sf::Color a, sf::Color b) {
    return sf::Color(static_cast<std::uint8_t>(a.r * b.r / 255), static_cast<std::uint8_t>(a.g * b.g / 255),
                     static_cast<std::uint8_t>(a.b * b.b / 255), 255);
}

BackgroundLayer MakeLayer(SpriteID sprite, sf::Color bottomColor, sf::Color tint) {
    return BackgroundLayer{sprite, tint, Multiply(bottomColor, tint)};
}
}

void LoadAssets(EngineView& engine, const std::string& resourcePath, Assets& a) {
    ECSEngine::SpriteManager& sprites = engine.GetSpriteManager();
    SheetLoader sheet(sprites, resourcePath);
    sprites.SetColorKey(sheet.mBackgrounds, sf::Color::Black);

    a.white = ECSEngine::SpriteManager::kWhiteSprite;

    {
        constexpr unsigned kSize = 64;
        sf::Image glow(sf::Vector2u(kSize, kSize), sf::Color::Transparent);
        for (unsigned y = 0; y < kSize; ++y) {
            for (unsigned x = 0; x < kSize; ++x) {
                const float dx = (static_cast<float>(x) + 0.5f) / kSize * 2.f - 1.f;
                const float dy = (static_cast<float>(y) + 0.5f) / kSize * 2.f - 1.f;
                const float d = std::min(1.f, std::sqrt(dx * dx + dy * dy));
                const float alpha = (1.f - d) * (1.f - d);
                glow.setPixel({x, y}, sf::Color(255, 255, 255, static_cast<std::uint8_t>(alpha * 255)));
            }
        }
        a.glow = sprites.RegisterImage("radial-glow", glow);
    }

    const sf::Color gold(180, 132, 0), blue(91, 175, 207), pink(252, 169, 236), cyan(142, 230, 246);
    const SpriteID bgGoldHills = sheet.Background(1, 3);
    const SpriteID bgPinkHills = sheet.Background(2, 3);
    const SpriteID bgCactus = sheet.Background(2, 0);
    const SpriteID bgLagoon = sheet.Background(3, 0);
    const SpriteID bgPinkMushrooms = sheet.Background(2, 1);
    const SpriteID bgGoldMushrooms = sheet.Background(3, 1);
    const SpriteID bgCyanMushrooms = sheet.Background(2, 2);
    const SpriteID bgTreeHills = sheet.Background(1, 1);

    a.playerJump = sheet.Character(3, 3);
    a.playerWalk = {sheet.Character(3, 4), sheet.Character(3, 5)};
    a.playerIdle = {sheet.Character(3, 6), sheet.Character(3, 6), sheet.Character(3, 6),
                    sheet.Character(4, 0)};
    a.playerHit = sheet.Character(3, 7);
    a.playerFront = sheet.Character(4, 0);
    a.playerDuck = sheet.Character(4, 1);
    a.friendWalk = {sheet.Character(0, 1), sheet.Character(0, 2)};

    a.slime = {sheet.Enemy(2, 2), sheet.Enemy(2, 3)};
    a.slimeDead = sheet.Enemy(2, 4);
    a.spikySlime = {sheet.Enemy(1, 6), sheet.Enemy(1, 7)};
    a.spikyDead = sheet.Enemy(2, 0);
    a.snail = {sheet.Enemy(1, 1), sheet.Enemy(1, 2)};
    a.snailShell = sheet.Enemy(1, 3);
    a.mouse = {sheet.Enemy(4, 0), sheet.Enemy(4, 1)};
    a.mouseDead = sheet.Enemy(4, 2);
    a.fly = {sheet.Enemy(5, 2), sheet.Enemy(5, 4)};
    a.flyDead = sheet.Enemy(5, 3);
    a.bee = {sheet.Enemy(7, 1), sheet.Enemy(7, 2)};
    a.beeDead = sheet.Enemy(3, 5);
    a.fish = {sheet.Enemy(6, 3), sheet.Enemy(6, 4)};
    a.saw = {sheet.Enemy(3, 6), sheet.Enemy(3, 7)};

    a.gems = {sheet.Tile(14, 5), sheet.Tile(14, 2), sheet.Tile(14, 4), sheet.Tile(14, 3)};
    a.star = sheet.Tile(10, 5);
    a.heartFull = sheet.Tile(13, 0);
    a.heartHalf = sheet.Tile(12, 16);
    a.heartEmpty = sheet.Tile(12, 17);
    a.heartPickup = sheet.Tile(13, 17);
    a.doorTop = sheet.Tile(15, 0);
    a.doorBottom = sheet.Tile(15, 1);
    a.doorLockedTop = sheet.Tile(15, 2);
    a.doorLockedBottom = sheet.Tile(15, 3);
    a.flagPole = sheet.Tile(14, 10);
    a.springUp = sheet.Tile(10, 6);
    a.springDown = sheet.Tile(10, 7);
    a.spikes = sheet.Tile(10, 8);
    a.torchLit = {sheet.Tile(0, 6), sheet.Tile(0, 7)};
    a.torchUnlit = sheet.Tile(0, 8);
    a.waterTop = {sheet.Tile(11, 10), sheet.Tile(11, 11)};
    a.waterBody = sheet.Tile(11, 12);
    a.lavaTop = {sheet.Tile(0, 3)};
    a.lavaBody = sheet.Tile(0, 4);
    a.sign = sheet.Tile(10, 13);
    a.signArrow = sheet.Tile(10, 10);
    a.signExit = sheet.Tile(10, 12);
    a.brick = sheet.Tile(15, 16);
    a.crystal = sheet.Tile(16, 2);
    a.sparkle = sheet.Tile(16, 3);
    for (int d = 0; d < 10; ++d) a.digits[static_cast<std::size_t>(d)] = sheet.Tile(13, 13 - d);
    a.times = sheet.Tile(13, 3);

    const SpriteID grassTuft = sheet.Tile(14, 0);
    const SpriteID pinkPlant = sheet.Tile(14, 1);
    const SpriteID mushroom = sheet.Tile(11, 1);
    const SpriteID mushroom2 = sheet.Tile(11, 2);
    const SpriteID cactus = sheet.Tile(15, 12);
    const SpriteID bush = sheet.Tile(15, 13);
    const SpriteID rock = sheet.Tile(10, 9);

    const std::vector<SpriteID> flagBlue = {sheet.Tile(14, 6), sheet.Tile(14, 7)};
    const std::vector<SpriteID> flagPink = {sheet.Tile(14, 11), sheet.Tile(14, 12)};
    const std::vector<SpriteID> flagYellow = {sheet.Tile(14, 13), sheet.Tile(14, 14)};

    Theme& meadow = a.themes[0];
    meadow.name = "Sunny Meadow";
    meadow.terrain = sheet.Terrain(93);
    meadow.skyTop = sf::Color(96, 170, 255);
    meadow.skyBottom = sf::Color(200, 236, 255);
    meadow.far = MakeLayer(bgGoldHills, gold, sf::Color(205, 215, 255));
    meadow.mid = MakeLayer(bgCyanMushrooms, cyan, sf::Color(220, 230, 255));
    meadow.near = MakeLayer(bgTreeHills, gold, sf::Color(150, 230, 120));
    meadow.decor = {grassTuft, grassTuft, mushroom, bush, rock};
    meadow.flagFrames = flagYellow;
    meadow.key = sheet.Tile(12, 1);
    meadow.lock = sheet.Tile(11, 6);
    meadow.dustColor = sf::Color(170, 140, 90);

    Theme& lagoon = a.themes[1];
    lagoon.name = "Candy Lagoon";
    lagoon.terrain = sheet.Terrain(121);
    lagoon.skyTop = sf::Color(255, 150, 200);
    lagoon.skyBottom = sf::Color(255, 225, 200);
    lagoon.far = MakeLayer(bgPinkHills, pink, sf::Color(255, 210, 235));
    lagoon.mid = MakeLayer(bgLagoon, blue, sf::Color(255, 255, 255));
    lagoon.near = MakeLayer(bgPinkMushrooms, pink, sf::Color(235, 190, 240));
    lagoon.decor = {pinkPlant, cactus, bush, mushroom2};
    lagoon.flagFrames = flagPink;
    lagoon.key = sheet.Tile(11, 16);
    lagoon.lock = sheet.Tile(11, 3);
    lagoon.dustColor = sf::Color(255, 160, 220);

    Theme& cave = a.themes[2];
    cave.name = "Echo Caverns";
    cave.terrain = sheet.Terrain(37);
    cave.skyTop = sf::Color(12, 8, 26);
    cave.skyBottom = sf::Color(40, 24, 60);
    cave.far = MakeLayer(bgGoldMushrooms, gold, sf::Color(70, 60, 110));
    cave.mid = MakeLayer(bgCactus, gold, sf::Color(90, 70, 120));
    cave.near = MakeLayer(bgPinkMushrooms, pink, sf::Color(110, 80, 130));
    cave.dark = true;
    cave.lava = true;
    cave.decor = {mushroom, mushroom2, rock};
    cave.flagFrames = flagBlue;
    cave.key = sheet.Tile(12, 0);
    cave.lock = sheet.Tile(11, 5);
    cave.dustColor = sf::Color(120, 90, 70);

    std::cout << "Registered " << sprites.GetSpriteCount() << " sprites in a "
              << ECSEngine::SpriteManager::kAtlasSize << "x" << ECSEngine::SpriteManager::kAtlasSize
              << " sprite sheet\n";
    sprites.ClearImageCache();
    if (const char* dump = std::getenv("STARHOPPER_DUMP_ATLAS")) {
        if (sprites.SaveAtlas(dump)) std::cout << "Sprite sheet written to " << dump << "\n";
    }

    ECSEngine::SoundManager& sounds = engine.GetSoundManager();
    sounds.RegisterSound(resourcePath + "sfx_jump.ogg", "jump");
    sounds.RegisterSound(resourcePath + "sfx_jump-high.ogg", "spring");
    sounds.RegisterSound(resourcePath + "sfx_gem.ogg", "gem");
    sounds.RegisterSound(resourcePath + "error_008.ogg", "hurt");
    sounds.RegisterSound(resourcePath + "footstep_grass_003.ogg", "step");
    sounds.RegisterSound(resourcePath + "footstep_snow_001.ogg", "stomp");
    sounds.RegisterSound(resourcePath + "laserLarge_000.ogg", "unlock");
    sounds.RegisterSound(resourcePath + "sfx_gem.ogg", "checkpoint");
    sounds.RegisterSound(resourcePath + "footstep_snow_001.ogg", "move");
    sounds.RegisterSound(resourcePath + "sfx_jump.ogg", "select");

    ECSEngine::FontManager& fonts = engine.GetFontManager();
    fonts.RegisterFont(resourcePath + "fonts/DejaVuSans-Bold.ttf", "default");
    fonts.RegisterFont(resourcePath + "fonts/DejaVuSans.ttf", "regular");
}
}
