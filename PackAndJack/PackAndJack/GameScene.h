#pragma once
#include "Scene.h"
#include "Camera.h"

class Jack;
class Pack;
class GameMap;

class GameScene : public Scene
{
public:
    void Init() override;

protected:
    void OnUpdate() override;
    void OnRelease() override;
    void OnRenderLeftWindow(HDC hdc, const RECT& area) override;

private:
    void ChangeView(ViewMode mode);

    ViewMode m_viewMode = ViewMode::Jack;

    Jack* m_jack = nullptr;
    Pack* m_pack = nullptr;
    GameMap* m_map = nullptr;

    Camera m_jackCamera;
    Camera m_packCamera;

    Camera* m_activeCamera = nullptr;
};