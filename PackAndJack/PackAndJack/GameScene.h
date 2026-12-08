#pragma once
#include "Scene.h"
#include "Camera.h"
#include <vector>

class Jack;
class Pack;
class GameMap;
class Texture;
class Valuable;
class GameScene : public Scene
{
public:
    void Init() override;
    void SpawnVaulable();

protected:
    void OnUpdate() override;
    void OnRelease() override;
    void OnRenderSubWindow(SubWindowType type,HDC hdc,const RECT& area) override;

    void OnRender(HDC hdc) override;

    void JackSightRender(HDC hdc, bool& retFlag);

private:
    void RenderPovContent(HDC hdc, const RECT& area);
    void RenderItemContent(HDC hdc, const RECT& area);

    std::vector<POINT> BuildJackSightPolygon() const; //전방 부채꼴 시야.
    std::vector<POINT> BuildJackNearSightPolygon() const; //전방위 원형 시야.

    void ChangeView(ViewMode mode);

    ViewMode m_viewMode = ViewMode::Jack;

    Camera m_jackCamera;
    Camera m_packCamera;
    Camera* m_activeCamera = nullptr;

private:
    //서브창 관련 필드
    Texture* m_jackIcon = nullptr;
    Texture* m_packIcon = nullptr;
    Texture* m_flashlightIcon = nullptr;
    Texture* m_moneyBagIcon = nullptr;
private:
    //오브젝트들
    Jack* m_jack = nullptr;
    Pack* m_pack = nullptr;
    GameMap* m_map = nullptr;

    std::vector<Valuable*> m_valuables;
};