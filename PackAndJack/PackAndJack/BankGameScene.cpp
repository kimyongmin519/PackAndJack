#include "pch.h"
#include "BankGameScene.h"

GameStageConfig BankGameScene::GetStageConfig() const
{
    return {
        L"Bank_Map\\Bank_Map_View.json",
        L"Sound\\MainGame_Bgm.mp3",
        120.f
    };
}

void BankGameScene::SpawnStageGuards()
{
    Guard& guard = CreateGuard(1, 6);
    SetGuardPatrol(guard, { { 2, 7 }, { 48, 7},{ 3, 37 }, { 45, 47 }, {13,12 },{33,12} });

    Guard& guard2 = CreateGuard(48, 6);
    SetGuardPatrol(guard, { { 45, 47 }, { 3, 37},{ 48, 7 }, { 2, 7 }, { 33, 12 },{13,12 } });

    Guard& guard3 = CreateGuard(24, 17);
    SetGuardPatrol(guard3, { { 13, 16}, { 41, 19},{ 48, 12 }, { 16, 25 }, {1,16} });

    Guard& guard4 = CreateGuard(14, 25);
    SetGuardPatrol(guard4, { { 2, 7 }, { 48, 7},{ 3, 37 }, { 45, 47 }, {13,12 },{33,12} });

    Guard& guard5 = CreateGuard(39, 36);
    SetGuardPatrol(guard5, { { 1, 16}, { 16, 25},{ 48, 12 }, { 41, 19}, { 13, 16} });

    Guard& guard6 = CreateGuard(1, 38);
    SetGuardPatrol(guard6, { { 45, 47 }, { 3, 37},{ 48, 7 }, { 2, 7 }, { 33, 12 },{13,12 } });

    Guard& guard7 = CreateGuard(48, 30);
    SetGuardPatrol(guard7, { { 13, 16}, { 41, 19},{ 48, 12 }, { 16, 25 }, {1,16} });

}

void BankGameScene::SpawnStageValuables()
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
            { ValuableType::Money, 16, 9 },
            { ValuableType::Money, 9, 20 },
            { ValuableType::Money, 18, 38 },
            { ValuableType::Money, 1, 34},
            { ValuableType::Money, 30, 17 },
            { ValuableType::Money, 47, 23 },
            { ValuableType::Money, 40, 36 },
            { ValuableType::Money, 48, 6 },
            { ValuableType::Money, 41, 10},
            { ValuableType::Money, 13, 13 },
        }
    };

    int rand = std::rand() % 2;

    const vector<ValuableSpawn> selectedPreset = presets[rand];

    for (const ValuableSpawn& spawn : selectedPreset)
    {
        CreateValuableAtTile(
            spawn.column, spawn.row, spawn.type, spawn.bonusX, spawn.bonusY);
    }
}