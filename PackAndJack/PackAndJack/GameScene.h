#pragma once
#include "Scene.h"
#include "Camera.h"
#include <vector>

class Jack;
class Pack;
class GameMap;
class Texture;
class Valuable;
class PlayerController;
class GameScene : public Scene
{
public:
    void Init() override;
    void SpawnVaulable();

protected:
    void OnRender(HDC hdc) override;
    void OnRelease() override;
    void OnRenderSubWindow(SubWindowType type,HDC hdc,const RECT& area) override;


    void JackSightRender(HDC hdc, bool& retFlag);
    HRGN BuildJackSightRegion(float surfaceDepth) const;
private:
    void CreateValuableAtTile(int column, int row, ValuableType type, int bonusX = 0, int bonusY = 0);

    void RenderPovContent(HDC hdc, const RECT& area);
    void RenderItemContent(HDC hdc, const RECT& area);
    void RenderCollectionContect(HDC hdc, const RECT& area);

    void OnValuableCollected(Valuable* valuable);

    std::vector<POINT> BuildJackSightPolygon(float surfaceDepth = 0.f) const; //전방 부채꼴 시야.
    std::vector<POINT> BuildJackNearSightPolygon(float surfaceDepth = 0.f) const; //전방위 원형 시야.

    ViewMode m_viewMode = ViewMode::Jack;

    Camera* m_activeCam = nullptr;

private:
    //서브창 관련 필드
    Texture* m_jackIcon = nullptr;
    Texture* m_packIcon = nullptr;
    Texture* m_flashlightIcon = nullptr;
    Texture* m_moneyBagIcon = nullptr;
private:
    //오브젝트들
    Jack* m_jack = nullptr;

    PlayerController* m_player = nullptr;
    GameMap* m_map = nullptr;

    std::vector<Valuable*> m_valuables;

    int m_collectedMoney = 0;
    int m_totalMoney = 0;
    bool m_isCleared = false;

    void SyncPlayerView();
};