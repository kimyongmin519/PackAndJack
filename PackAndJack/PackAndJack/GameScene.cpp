#include "pch.h"
#include "GameScene.h"
#include "GameMap.h"
#include "TileMapData.h"
#include "ResourceManager.h"
#include "CollisionManager.h"
#include "Pack.h"
#include "Jack.h"
#include "Core.h"

void GameScene::Init()
{
    // 맵
    m_map = AddObject<GameMap>(Layer::BackGround);

    auto filePath =
        GET_SINGLE(ResourceManager)->GetResPath()
        / L"Texture"
        / L"Map"
        / L"Tutorial_Map"
        / L"Tutorial_Map_View.json";

    if (!m_map->Load(filePath))
    {
        m_map->Destroy();
        m_map = nullptr;

        ::MessageBoxW(
            nullptr,
            L"튜토리얼 타일맵 로딩 실패",
            L"ERROR",
            MB_OK);

        return;
    }

    int wallCount = m_map->CreateColliders(*this);
    cout << "Created wall colliders: " << wallCount << endl;

    GET_SINGLE(CollisionManager)->SetLayerCollision(
        Layer::Player, Layer::Obstacle, true);

    // 잭
    m_jack = AddObject<Jack>(Layer::Player);

    m_jack->SetPos({
        MAP_WIDTH / 2.f,
        MAP_HEIGHT / 2.f
    });
    m_jackCamera.SetTarget(m_jack);
    m_jackCamera.SetViewSize({ 1280.f, 720.f });

    // 팩
    m_pack = AddObject<Pack>(Layer::Default);
    m_packCamera.SetPosition({
        MAP_WIDTH / 2.f,
        MAP_HEIGHT / 2.f
    });

    float zoomX = WINDOW_WIDTH / MAP_WIDTH;
    float zoomY = WINDOW_HEIGHT / MAP_HEIGHT;
    float fitZoom = std::min(zoomX, zoomY);

    m_packCamera.SetTarget(nullptr);
    m_packCamera.SetViewSize({
        WINDOW_WIDTH / fitZoom,
        WINDOW_HEIGHT / fitZoom
    });

    m_pack->SetCamera(&m_packCamera);

    // 처음에는 잭으로.
    ChangeView(ViewMode::Jack);
}

void GameScene::OnUpdate()
{
    if (m_jack == nullptr || m_pack == nullptr)
        return;

    if (GET_KEYDOWN(Key::TAB))
    {
        if (m_viewMode == ViewMode::Jack)
            ChangeView(ViewMode::Pack);
        else
            ChangeView(ViewMode::Jack);
    }
}

void GameScene::OnRelease()
{
    GET_SINGLE(Core)->SetPackMode(false);

    m_jackCamera.SetTarget(nullptr);
    m_packCamera.SetTarget(nullptr);

    m_activeCamera = nullptr;
    m_map = nullptr;
    m_jack = nullptr;
    m_pack = nullptr;
}

void GameScene::ChangeView(ViewMode mode)
{
    if (m_map == nullptr ||
        m_jack == nullptr ||
        m_pack == nullptr)
        return;

    m_viewMode = mode;

    bool isPack = (mode == ViewMode::Pack);

    if (isPack)
        m_activeCamera = &m_packCamera;
    else
        m_activeCamera = &m_jackCamera;

    // 현재 시점으로 맵과 잭을 그림
    m_map->SetCamera(m_activeCamera);
    m_jack->SetCamera(m_activeCamera);

    // 입력 전환
    m_jack->SetMoveEnabled(!isPack);
    m_pack->SetControlEnabled(isPack);

    GET_SINGLE(Core)->SetPackMode(isPack); // 실제 메인 창 출력 전환
}


void GameScene::OnRenderLeftWindow(HDC hdc, const RECT& area)
{
    const wchar_t* text = m_viewMode == ViewMode::Jack
        ? L"잭 시점"
        : L"팩 시점";

    ::SelectObject(hdc, ::GetStockObject(DEFAULT_GUI_FONT));
    ::SetBkMode(hdc, TRANSPARENT);
    ::SetTextColor(hdc, RGB(255, 255, 255));

    RECT textArea = area;
    ::DrawTextW(hdc, text, -1, &textArea,
        DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}
