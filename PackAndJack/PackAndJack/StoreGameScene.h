#pragma once
#include "GameScene.h"

class StoreGameScene : public GameScene
{
protected:
    GameStageConfig GetStageConfig() const override;
    void SpawnStageGuards() override;
    void SpawnStageValuables() override;
};