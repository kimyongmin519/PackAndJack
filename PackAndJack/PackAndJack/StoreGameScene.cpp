#include "pch.h"
#include "StoreGameScene.h"

GameStageConfig StoreGameScene::GetStageConfig() const
{
    return {
        L"Store_Map\\Store_Map_View.json",
        L"Sound\\MainGame_Bgm.mp3",
        60.f
    };
}

void StoreGameScene::SpawnStageGuards()
{
    Guard& guard = CreateGuard(10, 7);
    SetGuardPatrol(guard, { { 1, 13 }, { 18, 13},{ 18, 1 }, { 1, 1 } });

    Guard& guard2 = CreateGuard(18, 13);
    SetGuardPatrol(guard2, { { 5, 9 }, { 14, 2},{ 2, 5 }, { 18, 13 } });

    //Guard& guard3 = CreateGuard(1, 13);
    //SetGuardPatrol(guard3, { { 7, 11}, { 17, 4},{ 2, 4 }, { 1, 13 } });
}

void StoreGameScene::SpawnStageValuables()
{
    struct ValuableSpawn
    {
        ValuableType type;
        int column;
        int row;
        int bonusX = 0;
        int bonusY = 0;
    };

    static const std::vector<ValuableSpawn> presets[] =
    {
        {
            { ValuableType::Ramen, 9, 7, 32, 32 },
            { ValuableType::Ramen, 2, 4, 32, 24 },
            { ValuableType::Money, 12, 3 },
            { ValuableType::Snack, 14, 13 },
            { ValuableType::Snack, 18, 1 },
            { ValuableType::Ramen, 12, 13 },
            { ValuableType::Ramen, 4, 3 }
        },

        {
            { ValuableType::Money, 7, 3 },
            { ValuableType::Money, 1, 13 },
            { ValuableType::Snack, 15, 3 },
            { ValuableType::Snack, 1, 8 },
            { ValuableType::Snack, 10, 13 },
            { ValuableType::Ramen, 15, 6 },
        },
    };

    int rand = std::rand() % 2;

    const vector<ValuableSpawn> selectedPreset = presets[rand];

    for (const ValuableSpawn& spawn : selectedPreset)
    {
        CreateValuableAtTile(
            spawn.column, spawn.row, spawn.type, spawn.bonusX, spawn.bonusY);
    }
}