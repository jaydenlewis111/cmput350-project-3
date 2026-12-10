#pragma once

#include <memory>

#include "Assets.h"
#include "Game.h"

namespace Starhopper {
ScenePtr MakeMenuScene(const std::shared_ptr<GameContext>& ctx);
ScenePtr MakeHowToPlayScene(const std::shared_ptr<GameContext>& ctx);
ScenePtr MakeGameScene(const std::shared_ptr<GameContext>& ctx, int level);
ScenePtr MakePauseScene(const std::shared_ptr<GameContext>& ctx);
ScenePtr MakeLevelCompleteScene(const std::shared_ptr<GameContext>& ctx);
ScenePtr MakeGameOverScene(const std::shared_ptr<GameContext>& ctx);
ScenePtr MakeVictoryScene(const std::shared_ptr<GameContext>& ctx);

void StartNewGame(const std::shared_ptr<GameContext>& ctx);
void ReplaceLevel(const std::shared_ptr<GameContext>& ctx, int level);
void QuitToMenu(const std::shared_ptr<GameContext>& ctx);
}
