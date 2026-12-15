#include "pch.h"
#include "GameScene.h"
#include "GameMap.h"
#include "TileMapData.h"
#include "ResourceManager.h"
#include "CollisionManager.h"
#include "Pack.h"
#include "Jack.h"
#include "Core.h"
#include "Valuable.h"
#include "SubWindowManager.h"
#include "SightBuilder.h"
#include <cmath>
#include <numbers>
#include "PlayerController.h"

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
        / L"Store_Map"
        / L"Store_Map_View.json";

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

    GET_SINGLE(CollisionManager)->SetLayerCollision(
        Layer::Player, Layer::Obstacle, true);

    m_player = AddObject<PlayerController>(Layer::Default);
    m_player->SetViewChangedCallback(
        [this]()
        {
            this->SyncPlayerView();
        }  //this를 캡쳐해야 이 객체 멤버 함수인지 알 수 있다.
    );

    const TileMapData& mapData = m_map->GetTileMapData();
    Vec2 mapSize = { static_cast<float>(mapData.GetWorldWidth()),
                    static_cast<float>(mapData.GetWorldHeight()) };
    m_player->Init(*this, mapSize);

    m_jack = m_player->GetJack();
    
    SpawnVaulable();
    m_collectedMoney = 0;
    for (Valuable* valuable : m_valuables)
    {
        m_totalMoney += valuable->GetValue();
    }
    m_isCleared = false;

    GET_SINGLE(SubWindowManager)->SetVisible(
        SubWindowType::Pov, true);
    GET_SINGLE(SubWindowManager)->SetVisible(
        SubWindowType::Item, true);
    GET_SINGLE(SubWindowManager)->SetVisible(
        SubWindowType::Collection, true);
}

void GameScene::SpawnVaulable()
{
    CreateValuableAtTile(9, 7, ValuableType::Ramen, 32, 24);
    CreateValuableAtTile(12, 3, ValuableType::Money);
}

void GameScene::OnRelease()
{
    if (m_player != nullptr)
        m_player->SetViewChangedCallback(nullptr);

    GET_SINGLE(Core)->SetPackMode(false);

    m_activeCam = nullptr;
    m_player = nullptr;
    m_map = nullptr;
    m_jack = nullptr;

    m_valuables.clear();

    for (Valuable* item : m_valuables)
        item->SetCollectedCallback(nullptr);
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
    case SubWindowType::Collection:
        RenderCollectionContect(hdc, area);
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
    const wchar_t* hintText = isJack ? L"Tab으로 팩으로 전환" : L"Tab으로 잭으로 전환";

    const float width =  static_cast<float>(area.right - area.left);
    const float height = static_cast<float>(area.bottom - area.top);

    //아이콘.
    if (icon != nullptr)
    {
        const float iconSize = 96.f;

        const Vec2 iconPosition = {
            area.left + (width * 0.5f),
            area.top + (height * 0.35f)
        };

        Utils::DrawTexture(
            hdc,
            icon,
            iconPosition,
            { iconSize, iconSize });
    }

    //텍스트.
    RECT textArea = area;
    textArea.top = area.top + static_cast<LONG>(height * 0.4f);

    {
        GDISelector gdiSelector(hdc, FontType::DefaultSmall);

        ::SetBkMode(hdc, TRANSPARENT);
        ::SetTextColor(hdc, RGB(255, 255, 255));

        ::DrawTextW( hdc, text,-1, &textArea, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }

    {
        GDISelector fontSelector(hdc, FontType::Description);
        ::SetTextColor(hdc, RGB(180, 180, 180));

        RECT hintArea = area;
        hintArea.left += 4;
        hintArea.right -= 4;
        hintArea.top = area.top + ((height * 0.825f));
        hintArea.bottom = area.bottom;

        ::DrawTextW(hdc, hintText, -1, &hintArea,
            DT_CENTER | DT_WORDBREAK);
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

        const Vec2 iconPosition = {area.left + width * 0.5f, area.top + (height * 0.325f)};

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
        itemArea.top = area.top + (height * 0.55);
        itemArea.bottom = area.top + (height * 0.8f);

        ::DrawTextW(hdc, itemName, -1, &itemArea,
            DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }

    {
        GDISelector fontSelector(hdc, FontType::Description);
        ::SetTextColor(hdc, RGB(180, 180, 180));

        RECT hintArea = area;
        hintArea.left += 4;
        hintArea.right -= 4;
        hintArea.top = area.top + (height * 0.8f);
        hintArea.bottom = area.bottom;

        ::DrawTextW(hdc, hintText, -1, &hintArea,
            DT_CENTER | DT_WORDBREAK);
    }

    // 제목 아래부터 장비 이름 위까지는 아이콘 영역으로 비워둔다.
}

void GameScene::RenderCollectionContect(HDC hdc, const RECT& area)
{
    const LONG width = area.right - area.left;
    const LONG height = area.bottom - area.top;

    const float centerX = static_cast<float>(area.left + (width * 0.5f));
    const Vec2 textSize = { width - 20.f, 40.f };

    {
        GDISelector selector(hdc, FontType::DefaultSmall);

        Utils::DrawTextColorBox(hdc,
            { centerX, area.top + (height * 0.425f) },
            textSize, L"목표 금액",
            RGB(255, 255, 255));

        std::wstring countStr =
            std::to_wstring(m_collectedMoney) + L"/" + std::to_wstring(m_totalMoney);
        Utils::DrawTextColorBox(hdc,
            { centerX, area.top + (height * 0.575f) },
            textSize, countStr.c_str(),
            RGB(225, 225, 0));
    }
}

void GameScene::OnValuableCollected(Valuable* valuable)
{
    if (m_isCleared)
        return;

    m_collectedMoney += valuable->GetValue();

    std::cout << m_collectedMoney << " / " << m_totalMoney << std::endl;

    if (m_totalMoney > 0 && m_collectedMoney == m_totalMoney)
    {
        m_isCleared = true;
        std::cout << "CLEAR!" << std::endl;
    }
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
    if (m_viewMode != ViewMode::Jack || m_player == nullptr ||
        m_jack == nullptr || m_map == nullptr)
        return;

    HRGN brightRgn = BuildJackSightRegion(0.f);
    HRGN middleRgn = BuildJackSightRegion(25.f);
    HRGN outerRgn = BuildJackSightRegion(50.f);

    HRGN darkRgn = ::CreateRectRgn(
        0, 0, WINDOW_WIDTH, WINDOW_HEIGHT);

    HRGN regions[] = {
        brightRgn, middleRgn, outerRgn, darkRgn
    };

    // 하나라도 박으면 전부 해체
    if (brightRgn == nullptr || middleRgn == nullptr ||
        outerRgn == nullptr || darkRgn == nullptr)
    {
        for (HRGN region : regions)
        {
            if (region != nullptr)
                ::DeleteObject(region);
        }
        return;
    }

    const bool regionsReady =
        ::CombineRgn(darkRgn, darkRgn, outerRgn, RGN_DIFF) != ERROR &&
        ::CombineRgn(outerRgn, outerRgn, middleRgn, RGN_DIFF) != ERROR &&
        ::CombineRgn(middleRgn, middleRgn, brightRgn, RGN_DIFF) != ERROR;

    bool rendered = false;

    if (regionsReady)
    {
        HRGN shadeRegions[] = {
            middleRgn, outerRgn, darkRgn
        };

        const BYTE alphas[] = { 75, 150, 255 };

        const Vec2 screenSize = { WINDOW_WIDTH, WINDOW_HEIGHT};
        const Vec2 screenCenter = screenSize / 2.f;

        rendered = true;

        for (int i = 0; i < 3; ++i)
        {
            const int saveDC = ::SaveDC(hdc); //띠 제한 전에 DC 설정 세입.

            if (saveDC == 0)
            {
                rendered = false;
                break;
            }

            //shadeRegions영역으로 그리는 범위를 제한한다.
            const int clipResult = ::ExtSelectClipRgn(hdc, shadeRegions[i], RGN_AND); //여기서 RGN_AND는 그전 dc에 설정된 클리핑 영역과 교집합 하는거.

            if (clipResult != ERROR)
            {
                Utils::DrawAlpha(hdc, screenCenter, screenSize,
                    RGB(0, 0, 0), alphas[i]);
            }
            else
            {
                rendered = false;
            }

            ::RestoreDC(hdc, saveDC); //그전으로 복원

            if (!rendered)
                break;
        }
    }

    for (HRGN region : regions)
        ::DeleteObject(region);

    returnFlag = !rendered;
}

HRGN GameScene::BuildJackSightRegion(float surfaceDepth) const
{
    const std::vector<POINT> nearPoints = BuildJackNearSightPolygon(surfaceDepth);

    if (nearPoints.size() <= 0)
        return nullptr;

    HRGN sightRgn =
        ::CreatePolygonRgn(nearPoints.data()
            , static_cast<int>(nearPoints.size()), WINDING);

    if (sightRgn == nullptr)
        return nullptr;

    //손전등이 꺼져있으면 주변 시야만
    if (!m_jack->IsFlashlightEquipped())
        return sightRgn;

    const std::vector<POINT> flashlightPoints = BuildJackSightPolygon(surfaceDepth);
    
    if (flashlightPoints.size() < 3)
    {
        ::DeleteObject(sightRgn);
        return nullptr;
    }

    HRGN flashlightRgn = ::CreatePolygonRgn(flashlightPoints.data(),
        static_cast<int>(flashlightPoints.size()), WINDING);

    if (flashlightRgn == nullptr)
    {
        ::DeleteObject(sightRgn);
        return nullptr;
    }

    const int result = ::CombineRgn(sightRgn, sightRgn, flashlightRgn, RGN_OR);
    ::DeleteObject(flashlightRgn);

    if (result == ERROR)
    {
        ::DeleteObject(sightRgn);
        return nullptr;
    }

    return sightRgn;
}

void GameScene::CreateValuableAtTile(int column, int row, ValuableType type, int bonusX, int bonusY)
{
    const TileMapData& mapData = m_map->GetTileMapData();

    const Vec2 pos = {
        (column + 0.5f) * mapData.GetTileWidth(),
        (row + 0.5f) * mapData.GetTileHeight()
    };
    const Vec2 bonusPos = { bonusX, bonusY };

    Valuable* valuable = AddObject<Valuable>(Layer::Default);

    valuable->SetPos(pos + bonusPos);
    valuable->SetSize({ 50.f, 50.f });
    valuable->Init(type);
    valuable->SetJack(m_jack);
    valuable->SetCamera(m_activeCam);

    valuable->SetCollectedCallback(
        [this](Valuable* collectedItem)
        {
            OnValuableCollected(collectedItem);
        });

    m_valuables.push_back(valuable);

}

std::vector<POINT> GameScene::BuildJackSightPolygon(float surfaceDepth) const
{
    std::vector<POINT> points;

    if (m_player == nullptr || m_jack == nullptr || m_map == nullptr)
        return points;

    constexpr float SIGHT_DISTANCE = 500.f;
    constexpr float SIGHT_ANGLE = 60.f;
    constexpr int STEP_COUNT = 40;

    const Vec2 origin = m_jack->GetPos();
    const float lookAngle = m_jack->GetAngle() + 90.f;

    const std::vector<Vec2> worldPoints = SightBuilder::Build(
        origin,
        lookAngle,
        SIGHT_ANGLE,
        SIGHT_DISTANCE,
        STEP_COUNT);

    if (worldPoints.size() < 2)
        return points;

    points.reserve(worldPoints.size() + 1);

    // 부채꼴의 중심점.
    const Vec2 screenOrigin = m_player->GetJackCam().WorldToScreen(origin);

    points.push_back({
        std::lround(screenOrigin.x),
        std::lround(screenOrigin.y)
        });

    // 월드 좌표의 외곽점들을 화면 좌표로 변환.
    for (const Vec2& worldPoint : worldPoints)
    {
        const Vec2 toPoint = worldPoint - origin;
        const float distance = toPoint.Length();

        //끝점을 연장하되, 최대 시야 거리는 넘지않게.
        const float extendedDistance = std::min(distance + surfaceDepth, SIGHT_DISTANCE);
        const Vec2 extendedPoint = origin + (toPoint.Normalized() * extendedDistance);
        const Vec2 screenPoint = m_player->GetJackCam().WorldToScreen(extendedPoint);   

        points.push_back({
            std::lround(screenPoint.x),
            std::lround(screenPoint.y)
            });
    }

    return points;
}

std::vector<POINT> GameScene::BuildJackNearSightPolygon(float surfaceDepth) const
{
    std::vector<POINT> points;

    if (m_player == nullptr || m_jack == nullptr || m_map == nullptr)
        return points;

    constexpr float SIGHT_RADIUS = 100.f;
    constexpr int STEP_COUNT = 90;

    const Vec2 origin = m_jack->GetPos();

    const std::vector<Vec2> worldPoints = SightBuilder::Build(
        m_jack->GetPos(),
        180.f,
        360.f,
        SIGHT_RADIUS,
        STEP_COUNT);

    points.reserve(worldPoints.size());

    for (const Vec2& worldPoint : worldPoints)
    {
        const Vec2 toPoint = worldPoint - origin;
        const float distance = toPoint.Length();

        const float extendedDistance = std::min(distance + surfaceDepth, SIGHT_RADIUS);
        const Vec2 extendedPoint = origin + (toPoint.Normalized() * extendedDistance);
        const Vec2 screenPoint = m_player->GetJackCam().WorldToScreen(extendedPoint);

        points.push_back({
            std::lround(screenPoint.x),
            std::lround(screenPoint.y)
            });
    }

    return points;
}

void GameScene::SyncPlayerView()
{
    if (m_player == nullptr)
        return;

    m_viewMode = m_player->GetMode();
    m_activeCam = m_player->GetActiveCam();

    if (m_activeCam == nullptr)
        return;

    if (m_map != nullptr)
        m_map->SetCamera(m_activeCam);

    for (Valuable* valuable : m_valuables)
    {
        valuable->SetCamera(m_activeCam);
    }
}
