#pragma once

#include <array>
#include <string>
#include <vector>

#include "Game.h"
#include <SFML/Graphics/Color.hpp>

namespace Starhopper {
struct TerrainSet {
    enum Side { kTop = 1, kBottom = 2, kLeft = 4, kRight = 8 };
    SpriteID byExposed[16] = {};
    SpriteID platformLeft = 0, platformMiddle = 0, platformRight = 0, platformSingle = 0;

    SpriteID Solid(bool topOpen, bool bottomOpen, bool leftOpen, bool rightOpen) const {
        return byExposed[(topOpen ? kTop : 0) | (bottomOpen ? kBottom : 0) |
                         (leftOpen ? kLeft : 0) | (rightOpen ? kRight : 0)];
    }
};

struct BackgroundLayer {
    SpriteID sprite;
    sf::Color tint;
    sf::Color fill;
};

struct Theme {
    std::string name;
    TerrainSet terrain;
    sf::Color skyTop, skyBottom;
    BackgroundLayer far, mid, near;
    bool dark = false;
    bool lava = false;
    std::vector<SpriteID> decor;
    std::vector<SpriteID> flagFrames;
    SpriteID key, lock;
    sf::Color dustColor;
};

struct Assets {
    SpriteID white = 0;
    SpriteID glow = 0;

    std::vector<SpriteID> playerWalk, playerIdle;
    SpriteID playerJump, playerHit, playerFront, playerDuck;
    std::vector<SpriteID> friendWalk;

    std::vector<SpriteID> slime, spikySlime, snail, mouse, fly, bee, fish, saw;
    SpriteID slimeDead, spikyDead, snailShell, mouseDead, flyDead, beeDead;

    std::array<SpriteID, 4> gems;
    SpriteID star, heartFull, heartHalf, heartEmpty, heartPickup;
    SpriteID doorTop, doorBottom, doorLockedTop, doorLockedBottom;
    SpriteID flagPole;
    SpriteID springUp, springDown, spikes;
    std::vector<SpriteID> torchLit;
    SpriteID torchUnlit;
    std::vector<SpriteID> waterTop;
    SpriteID waterBody;
    std::vector<SpriteID> lavaTop;
    SpriteID lavaBody;
    SpriteID sign, signArrow, signExit, brick, crystal, sparkle;
    std::array<SpriteID, 10> digits;
    SpriteID times;

    std::array<Theme, kLevelCount> themes;
};

void LoadAssets(EngineView& engine, const std::string& resourcePath, Assets& out);

struct GameContext {
    EngineView* engine = nullptr;
    std::string resourcePath;
    Assets assets;
    GameSession session;
    int startLevel = 0;
    bool debugKeys = false;
};
}
