#include "pch.h"
#include "GameScene.h"
#include "GameMap.h"
#include "TileMapData.h"
#include "ResourceManager.h"
#include "CollisionManager.h"
#include "Pack.h"
#include "Jack.h"
#include "Core.h"
#include "TileRaycast.h"
#include "Valuable.h"
#include "SubWindowManager.h"
#include <cmath>
#include <numbers>

void GameScene::Init()
{
    //텍스쳐 로드
    m_jackIcon = GET_SINGLE(ResourceManager)->GetTexture(L"Jack_Icon");
    m_packIcon = GET_SINGLE(ResourceManager)->GetTexture(L"Pack_Icon");
    m_flashlightIcon = GET_SINGLE(ResourceManager)->GetTexture(L"Flashlight_Icon");
    m_moneyBagIcon = GET_SINGLE(ResourceManager)->GetTexture(L"MoneyBag_Icon");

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
            L"타일맵 로딩 실패",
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

    m_jack->SetPos({MAP_WIDTH / 9 ,MAP_HEIGHT / 32.f});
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

    //창
    GET_SINGLE(SubWindowManager)->SetVisible(SubWindowType::Pov, true);
    GET_SINGLE(SubWindowManager)->SetVisible(SubWindowType::Item, true);


    SpawnVaulable();

    m_pack->SetCamera(&m_packCamera);

    // 처음에는 잭으로.
    ChangeView(ViewMode::Jack);
}

void GameScene::SpawnVaulable()
{
    Valuable* valuable = AddObject<Valuable>(Layer::Default);

    valuable->SetPos(m_jack->GetPos() + Vec2{ 0, 300.f });
    valuable->SetSize({ 40.f, 40.f });
    valuable->SetJack(m_jack);

    m_valuables.push_back(valuable);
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
        GET_SINGLE(Core)->PlayViewSwitchNoise();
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

    m_valuables.clear();
}

void GameScene::ChangeView(ViewMode mode)
{
    if (m_map == nullptr ||  m_jack == nullptr || m_pack == nullptr)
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
    for (Valuable* valuable : m_valuables)
    {
        valuable->SetCamera(m_activeCamera);
    }

    // 입력 전환
    m_jack->SetMoveEnabled(!isPack);
    m_pack->SetControlEnabled(isPack);

    GET_SINGLE(Core)->SetPackMode(isPack); // 실제 메인 창 출력 전환
}

void GameScene::OnRenderSubWindow(SubWindowType type, HDC hdc, const RECT& area)
{
    switch (type)
    {
    case SubWindowType::Pov:
        RenderPovContent(hdc, area);
        break;
    case SubWindowType::Item:
        RenderItemContent(hdc, area);
        break;
    default:
        break;
    }
}

void GameScene::RenderPovContent(HDC hdc, const RECT& area)
{
    const bool isJack = m_viewMode == ViewMode::Jack;

    Texture* icon = isJack? m_jackIcon : m_packIcon;

    const wchar_t* text = isJack ? L"POV - 잭": L"POV - 팩";

    const float width =  static_cast<float>(area.right - area.left);
    const float height = static_cast<float>(area.bottom - area.top);

    //아이콘.
    if (icon != nullptr)
    {
        const float iconSize = 96.f;

        const Vec2 iconPosition = {
            area.left + width * 0.5f,
            area.top + height * 0.4f
        };

        Utils::DrawTexture(
            hdc,
            icon,
            iconPosition,
            { iconSize, iconSize });
    }

    //텍스트.
    RECT textArea = area;
    textArea.top = area.top + static_cast<LONG>(height * 0.6f);

    {
        GDISelector gdiSelector(hdc, FontType::DefaultSmall);

        ::SetBkMode(hdc, TRANSPARENT);
        ::SetTextColor(hdc, RGB(255, 255, 255));

        ::DrawTextW( hdc, text,-1, &textArea, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }
}

void GameScene::RenderItemContent(HDC hdc, const RECT& area)
{
    if (m_jack == nullptr)
        return;

    const bool isFlashlight = m_jack->IsFlashlightEquipped();
    const wchar_t* itemName = isFlashlight ? L"손전등" : L"돈 가방";
    const wchar_t* hintText = isFlashlight? L"우클릭으로 돈 가방 들기" : L"우클릭으로 손전등 들기";
    const Texture* icon = isFlashlight ? m_flashlightIcon : m_moneyBagIcon;

    const LONG width = area.right - area.left;
    const LONG height = area.bottom - area.top;

    //아이콘
    if (icon != nullptr)
    {
        const float iconSize = 84.f;

        const Vec2 iconPosition = {area.left + width * 0.5f, area.top + height * 0.325f};

        Utils::DrawTexture(hdc,
            icon,
            iconPosition,
            { iconSize, iconSize });
    }

    //텍스트
    ::SetBkMode(hdc, TRANSPARENT);
    {
        GDISelector fontSelector(hdc, FontType::DefaultSmall);
        ::SetTextColor(hdc, RGB(255, 255, 255));

        RECT itemArea = area;
        itemArea.top = area.top + height * 3 / 5;
        itemArea.bottom = area.top + height * 3 / 3.5f;

        ::DrawTextW(hdc, itemName, -1, &itemArea,
            DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }

    {
        GDISelector fontSelector(hdc, FontType::Description);
        ::SetTextColor(hdc, RGB(180, 180, 180));

        RECT hintArea = area;
        hintArea.left += 4;
        hintArea.right -= 4;
        hintArea.top = area.top + height * 3 / 3.5f;
        hintArea.bottom = area.bottom;

        ::DrawTextW(hdc, hintText, -1, &hintArea,
            DT_CENTER | DT_WORDBREAK);
    }

    // 제목 아래부터 장비 이름 위까지는 아이콘 영역으로 비워둔다.
}

void GameScene::OnRender(HDC hdc)
{
    bool returnFlag;
    JackSightRender(hdc, returnFlag);
    if (returnFlag) return;
}

void GameScene::JackSightRender(HDC hdc, bool& returnFlag)
{
    returnFlag = true;
    if (m_viewMode != ViewMode::Jack ||
        m_jack == nullptr || m_map == nullptr)
        return;

    const std::vector<POINT> points = BuildJackNearSightPolygon();

    if (points.size() < 3) //최소 3개의 포인트가 있어야 시야각을 그릴 수 있기 때문에.
        return;

    //실제로 보이는 영역.
    HRGN sightRgn = ::CreatePolygonRgn(points.data(), //Region(Rgn)은 화면에서 특정 영역의 모양을 표현하는 GDI이며 HRGN은 영역 자체에 접근하는 핸들이다.
        static_cast<int>(points.size()), WINDING); //points.data는 벡터가 저장한 원소 배열의 시작 포인터를 반환한다.
    //WINDING 매크로는 어느 부분을 다각형 내부로 판단할 것인가를 판별하는 규칙 중 하나인데 어려워서 걍 이거 고정으로 쓸려고 한다

    if (sightRgn == nullptr)
        return;

    if (m_jack->IsFlashlightEquipped())
    {
        const std::vector<POINT> flashlightPoints = BuildJackSightPolygon();

        if (flashlightPoints.size() < 3)
        {
            ::DeleteObject(sightRgn);
            return;
        }

        HRGN flashlightRgn = ::CreatePolygonRgn(flashlightPoints.data(),
            static_cast<int>(flashlightPoints.size()), WINDING);

        if (flashlightRgn == nullptr)
        {
            ::DeleteObject(sightRgn);
        }

        int unionResult = ::CombineRgn(sightRgn, sightRgn, flashlightRgn, RGN_OR);
        
        ::DeleteObject(flashlightRgn);

        if (unionResult == ERROR)
        {
            ::DeleteObject(sightRgn);
            return;
        }

    }

    //전체를 덮은 검고 큰 사각형 영역.
    HRGN darkRegion = ::CreateRectRgn(0, 0,
        static_cast<int>(WINDOW_WIDTH), static_cast<int>(WINDOW_HEIGHT));

    if (darkRegion == nullptr)
    {
        ::DeleteObject(sightRgn);
        return;
    }

    //검게 덮을 영역 = 전체화면(darkRegion) + 시야 영역(sightRegion),
    int result = ::CombineRgn(darkRegion, darkRegion, sightRgn, RGN_DIFF); //두 영역을 darkRegion에 병합시켜 넣는다, RGN_DIFF는 연산 방식이고 첫 영역에서 두번째 영역을 빼는 방식이다.

    if (result != ERROR) //영역이 유효하지않거나 삭제되었을 때 병합 시도 시 이 에러가 난다.
    {
        HBRUSH blackBrush = GET_SINGLE(ResourceManager)->GetBrush(BrushType::Black);
        ::FillRgn(hdc, darkRegion, blackBrush); //영역 안을 저 브러시로 해당 dc에 칠하게 하기.
    }

    ::DeleteObject(darkRegion);
    ::DeleteObject(sightRgn);
    returnFlag = false;
}

std::vector<POINT> GameScene::BuildJackSightPolygon() const
{
    std::vector<POINT> points;

    if (m_jack == nullptr || m_map == nullptr)
        return points;

    const float sightDistance = 600.f;
    const float sightAngle = 75.f; //전체 시야각
    const int rayCount = 181; //간격이 180이여도 간격을 만드는 점은 1개 더 필요하다. (울타리와 기둥)

    const float degToRad = std::numbers::pi_v<float> / 180.f;
    const Vec2 origin = m_jack->GetPos();

    //잭의 회전해서 이미지가 회전 보정값을 되돌린다.
    const float lookAngle = m_jack->GetAngle() + 90.f;
    const float startAngle = lookAngle - sightAngle * 0.5f;

    points.reserve(rayCount + 1); //저장공간만 미리 확보해둘려고 reserve로

    //다각형의 첫 점은 잭의 위치로
    Vec2 screenOrigin = m_jackCamera.WorldToScreen(origin);

    points.push_back({
        static_cast<LONG>(std::lround(screenOrigin.x)),
        static_cast<LONG>(std::lround(screenOrigin.y))
        });

    for (int i = 0; i < rayCount; ++i)
    {
        const float ratio = static_cast<float>(i) / (rayCount - 1); //광선의 순서를 비율로 변환.
        const float angle = (startAngle + (sightAngle * ratio)) * degToRad;

        const Vec2 direction = {
            std::cos(angle),
            std::sin(angle)
        };

        const TileRaycastHit hit = TileRaycast::RayCast(
            m_map->GetTileMapData(),
            origin,
            direction,
            sightDistance);

        Vec2 screenPoint = m_jackCamera.WorldToScreen(hit.point);

        points.push_back({
            static_cast<LONG>(std::lround(screenPoint.x)),
            static_cast<LONG>(std::lround(screenPoint.y))
            });
    }

    return points;
}

std::vector<POINT> GameScene::BuildJackNearSightPolygon() const
{
    std::vector<POINT> points;

    if (m_jack == nullptr || m_map == nullptr)
        return points;

    const float sightRadius = 125.f;
    const int rayCount = 360;

    const float fullAngle = std::numbers::pi_v<float> *2.f;

    const Vec2 origin = m_jack->GetPos();

    points.reserve(rayCount);

    for (int i = 0; i < rayCount; ++i)
    {
        const float angle =
            fullAngle * static_cast<float>(i) / rayCount;

        const Vec2 direction = {
            std::cos(angle),
            std::sin(angle)
        };

        const TileRaycastHit hit = TileRaycast::RayCast(
            m_map->GetTileMapData(),origin,direction,sightRadius);

        const Vec2 screenPoint = m_jackCamera.WorldToScreen(hit.point);

        points.push_back({
            static_cast<LONG>(std::lround(screenPoint.x)),
            static_cast<LONG>(std::lround(screenPoint.y))
            });
    }

    return points;
}
