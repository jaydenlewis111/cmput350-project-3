#pragma once

#include <map>
#include <memory>
#include <string>
#include <vector>

#include "Assets.h"
#include "Game.h"

namespace Starhopper {
struct LevelData {
    std::string name;
    std::string intro;
    int theme = 0;
    std::map<char, std::string> signs;
    std::vector<std::string> rows;

    int Width() const { return rows.empty() ? 0 : static_cast<int>(rows[0].size()); }
    int Height() const { return static_cast<int>(rows.size()); }
    char At(int x, int y) const {
        if (y < 0 || y >= Height() || x < 0 || x >= Width()) return ' ';
        return rows[static_cast<std::size_t>(y)][static_cast<std::size_t>(x)];
    }
};

bool LoadLevelFile(const std::string& path, LevelData& out, std::string& error);

struct LevelState {
    int index = 0;
    std::string name;
    std::string intro;
    const Theme* theme = nullptr;
    int gems = 0, totalGems = 0;
    int stars = 0, totalStars = 0;
    float time = 0.f;
    EntityID player = kNullEntity;
    EntityID camera = kNullEntity;
    Rect worldRect;
};

void BuildLevel(Scene& scene, const Assets& assets, const LevelData& data, LevelState& state);

void BuildBackground(Scene& scene, const Theme& theme, float worldWidth, float worldHeight);
}
