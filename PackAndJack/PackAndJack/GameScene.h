#pragma once
#include "Scene.h"
#include "Camera.h"
#include "GridPathFinder.h"
#include <vector>

struct GameStageConfig
{
    const wchar_t* mapFileName;
    const wchar_t* bgmFileName;
    float timeStarLimitSeconds = 60.f;
};

class Jack;
class Guard;
class Pack;
class GameMap;
class Texture;
class Valuable;
class PlayerController;
class CircleCollider;
class GameScene : public Scene
{
public:
    void Init() override;

protected:
    void OnUpdate() override;
    void OnRender(HDC hdc) override;
    void OnRelease() override;
    void OnRenderSubWindow(SubWindowType type,HDC hdc,const RECT& area) override;


    void JackSightRender(HDC hdc, bool& retFlag);
    HRGN BuildJackSightRegionFinal(float surfaceDepth) const;
private:
    void RenderPovContent(HDC hdc, const RECT& area);
    void RenderItemContent(HDC hdc, const RECT& area);
    void RenderCollectionContect(HDC hdc, const RECT& area);
    void RenderGageContent(HDC hdc, const RECT& area);
    void RenderCctvBatteryContent(HDC hdc, const RECT& area);

    void OnValuableCollected(Valuable* valuable);

    std::vector<POINT> BuildJackSightPolygon(float surfaceDepth = 0.f) const; //���� ��ä�� �þ�.
    std::vector<POINT> BuildJackNearSightPolygon(float surfaceDepth = 0.f) const;
    void UpdateJackSightCache(); //������ ���� �þ�.

    void SyncPlayerView();

    void RenderPathGrid(HDC hdc);

    std::vector<Vec2> m_debugPath;
    void RenderDebugPath(HDC hdc);
    void UpdateGuardChase();
    bool CanEscape() const;

protected:
    virtual GameStageConfig GetStageConfig() const abstract;
    virtual void SpawnStageGuards() abstract;
    virtual void SpawnStageValuables() abstract;
    void SetGuardPatrol(Guard& guard, const std::vector<POINT>& destinations);
    void CreateValuableAtTile(int column, int row, ValuableType type, int bonusX = 0, int bonusY = 0);
    Guard& CreateGuard(int column, int row);

    GameMap* m_map = nullptr;
    std::vector<Valuable*> m_valuables;
    int m_collectedMoney = 0;
    int m_totalMoney = 0;
private:
    Texture* m_jackIcon = nullptr;
    Texture* m_packIcon = nullptr;
    Texture* m_flashlightIcon = nullptr;
    Texture* m_moneyBagIcon = nullptr;
private:
    ViewMode m_viewMode = ViewMode::Jack;
    Camera* m_activeCam = nullptr;
    float m_stageElapsed = 0.f;
    float m_timeStarLimitSeconds = 60.f;

    Jack* m_jack = nullptr;
    CircleCollider* m_jackCollider = nullptr;
    std::vector<Vec2> m_jackSightWorldPoints;
    std::vector<Vec2> m_jackNearSightWorldPoints;
    PlayerController* m_player = nullptr;


    bool m_isCleared = false;
    bool m_isChasing = false;
    bool m_isCaught = false;

    //���?����
    GridPathFinder m_pathFinder;
    float m_chaseRepathRemaining = 0.f;

    Vec2 m_escapePos = {};
};
