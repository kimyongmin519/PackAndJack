#include "pch.h"
#include "GameScene.h"
#include "GameMap.h"
#include "Guard.h"
#include "TileMapData.h"
#include "ResourceManager.h"
#include "CollisionManager.h"
#include "Pack.h"
#include "Jack.h"
#include "Core.h"
#include "Valuable.h"
#include "SubWindowManager.h"
#include "SightBuilder.h"
#include "PlayerController.h"
#include "SoundManager.h"
#include "SceneManager.h"
#include <iterator>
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

    const GameStageConfig config = GetStageConfig();
    m_timeStarLimitSeconds = config.timeStarLimitSeconds;
    auto filePath =
        GET_SINGLE(ResourceManager)->GetResPath()
        / L"Texture"
        / L"Map"
        / config.mapFileName;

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
    GET_SINGLE(CollisionManager)->SetLayerCollision(
        Layer::Player, Layer::Enemy, true);
    GET_SINGLE(CollisionManager)->SetLayerCollision(
        Layer::Enemy, Layer::Enemy, true);
    GET_SINGLE(CollisionManager)->SetLayerCollision(
        Layer::Enemy, Layer::Obstacle, true);

    m_player = AddObject<PlayerController>(Layer::Default);
    m_player->SetViewChangedCallback(
        [this]()
        {
            this->SyncPlayerView();
        }  //this를 캡쳐해야 이 객체 멤버 함수인지 알 수 있다.
    );

    const TileMapData& mapData = m_map->GetTileMapData();
    if (!m_pathFinder.Build(mapData))
    {
        MessageBox(nullptr, L"패스 격자 생성 실패", L"ERROR", MB_OK);
        return;
    }
    Vec2 mapSize = { static_cast<float>(mapData.GetWorldWidth()),
                    static_cast<float>(mapData.GetWorldHeight()) };
    m_player->Init(*this, mapSize);

    m_jack = m_player->GetJack();
    m_jackCollider = m_jack->GetComponent<CircleCollider>();
    m_escapePos = m_jack->GetPos();

    m_isChasing = false;
    m_chaseRepathRemaining = 0.f;
    m_isCaught = false;
    m_jack->SetGuardContactCallback([this]()
        {
            if (m_isChasing && !m_isCaught)
            {
                m_isCaught = true;
                GET_SINGLE(Core)->SetChaseWarning(false);
                std::cout << "CAUGHT!" << std::endl;
            }
        });
    SpawnStageGuards();
    SpawnStageValuables();
   
    m_collectedMoney = 0;
    m_totalMoney = 0;
    m_stageElapsed = 0.f;
    GET_SINGLE(SceneManager)->SetStageResult({});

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
    GET_SINGLE(SubWindowManager)->SetVisible(
        SubWindowType::Settings, true);
    GET_SINGLE(SubWindowManager)->SetVisible(
        SubWindowType::Gage, true);

    //BGM 재생
    GET_SINGLE(SoundManager)->PlayBGM(config.bgmFileName);
}

void GameScene::OnRelease()
{
    if (m_player != nullptr)
        m_player->SetViewChangedCallback(nullptr);
    m_jack->SetGuardContactCallback(nullptr);

    GET_SINGLE(Core)->SetPackMode(false);
    GET_SINGLE(Core)->SetChaseWarning(false);

    m_activeCam = nullptr;
    m_player = nullptr;
    m_map = nullptr;
    m_jack = nullptr;

    m_valuables.clear();
    m_debugPath.clear(); //테스트 용2

    for (Valuable* item : m_valuables)
        item->SetCollectedCallback(nullptr);

    GET_SINGLE(Core)->SetGageShake(0.f);
    GET_SINGLE(SoundManager)->StopBGM();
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
    case SubWindowType::Gage:
        RenderGageContent(hdc, area);
        break;
    case SubWindowType::CctvBattery:
        RenderCctvBatteryContent(hdc, area);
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

    if (m_totalMoney > 0)
    {
        const int requiredMoney = m_totalMoney / 2 + m_totalMoney % 2;
        const wchar_t* statusText = nullptr;

        if (m_collectedMoney >= m_totalMoney)
            statusText = L"전부 채웠다!";
        else if (m_collectedMoney >= requiredMoney)
            statusText = L"이제부터 탈출 가능!";

        if (statusText != nullptr)
        {
            GDISelector descriptionSelector(hdc, FontType::Description);
            Utils::DrawTextColorBox(hdc,
                { centerX, area.top + (height * 0.82f) },
                { width - 20.f, 28.f }, statusText,
                RGB(255, 255, 255));
        }
    }
}
void GameScene::RenderGageContent(HDC hdc, const RECT& area)
{
    const RECT track = {
        area.left + 12,
        area.top + 10,
        area.right - 12,
        area.bottom - 10
    };

    const float detection = m_jack->GetDetection();
    const LONG trackWidth = track.right - track.left;
    LONG fillWidth = static_cast<LONG>(trackWidth * detection);
    
    if (m_isChasing)
        fillWidth = trackWidth;

    HBRUSH trackBrush = GET_SINGLE(ResourceManager)->GetBrush(BrushType::Black);
    ::FillRect(hdc, &track, trackBrush);

    if (m_jack == nullptr)
        return;

    if (fillWidth == 0)
        return;

    RECT fill = track;
    fill.right = fill.left + fillWidth;

    const int green = static_cast<int>(207.f + (54.f - 207.f) * detection);
    const int blue = static_cast<int>(120.f + (48.f - 120.f) * detection);

    HBRUSH fillBrush = ::CreateSolidBrush(RGB(238, green, blue));
    if (fillBrush == nullptr)
        return;

    ::FillRect(hdc, &fill, fillBrush);
    ::DeleteObject(fillBrush);
}
void GameScene::RenderCctvBatteryContent(HDC hdc, const RECT& area)
{
    if (m_player == nullptr)
        return;

    const RECT track = {
        area.left + 8,
        area.top + 4,
        area.right - 8,
        area.bottom - 4
    };

    ResourceManager* resources = GET_SINGLE(ResourceManager);
    HBRUSH trackBrush = resources->GetBrush(BrushType::Black);
    ::FillRect(hdc, &track, trackBrush);

    const float battery = m_player->GetCctvBattery();
    const LONG trackWidth = track.right - track.left;
    const LONG fillWidth = static_cast<LONG>(trackWidth * battery);
    if (fillWidth <= 0)
        return;

    RECT fill = track;
    fill.right = fill.left + fillWidth;

    HBRUSH fillBrush = resources->GetBrush(BrushType::TitleBackground);
    ::FillRect(hdc, &fill, fillBrush);
}

void GameScene::OnValuableCollected(Valuable* valuable)
{
    if (m_isCleared)
        return;

    m_collectedMoney += valuable->GetValue();
    m_jack->PlayCollectAnimation();

    std::cout << m_collectedMoney << " / " << m_totalMoney << std::endl;
    GET_SINGLE(SoundManager)->Play("Get");
}

void GameScene::OnUpdate()
{
    if (m_isCaught)
    {
        GET_SINGLE(SceneManager)->LoadScene(L"GameOver");
        return;
    }
    if (m_isCleared)
        return;

    if (m_isChasing || m_viewMode != ViewMode::Jack)
    {
        m_jackSightWorldPoints.clear();
        m_jackNearSightWorldPoints.clear();
    }
    else
    {
        UpdateJackSightCache();
    }

    m_stageElapsed += fDT;

    if (CanEscape())
    {
        m_isCleared = true;

        GET_SINGLE(SceneManager)->SetStageResult({
            m_collectedMoney,
            m_totalMoney,
            m_stageElapsed,
            m_timeStarLimitSeconds
            });

        GET_SINGLE(SceneManager)->TransitionTo(L"Result");
        return;
    }

    int observerCount = 0;
    Guard* debugGuard = nullptr;

    for (const auto& object : GetObjects(Layer::Enemy))
    {
        auto* guard = dynamic_cast<Guard*>(object.get());
        if (guard == nullptr || !guard->IsActive() || guard->IsDead())
            continue;

        if (debugGuard == nullptr)
            debugGuard = guard;

        if (m_jack != nullptr && guard->CanSeePlayer(*m_jack))
            ++observerCount;
    }

    if (m_jack != nullptr)
    {
        m_jack->UpdateDetection(observerCount, fDT);
        if (m_jack->GetDetection() > 0.2f)
            GET_SINGLE(Core)->SetGageShake(m_jack->GetDetection());
        if (m_isChasing)
        {
            GET_SINGLE(Core)->SetGageShake(1.f);
        };


        if (!m_isChasing && m_jack->GetDetection() >= 1.f)
        {
            m_isChasing = true;
            
            GET_SINGLE(Core)->SetChaseWarning(true);
            Time::HitStop(0.5f);
            GET_SINGLE(Core)->PlayWindowShake(GET_SINGLE(Core)->GetHwnd(), 0.5f,35);
            GET_SINGLE(SoundManager)->Play("Spotlight");
            GET_SINGLE(SoundManager)->PlayBGM(L"Sound\\Chase_Bgm.mp3");
        }
    }
    if (m_isChasing && m_jack != nullptr)
    {
        UpdateGuardChase();
        return;
    }

    //테스트 단축키들
    /*if (!Input::GetKeyDown(Key::F8) ||
        debugGuard == nullptr || m_activeCam == nullptr)
        return;

    const Vec2 goalWorld =
        m_activeCam->ScreenToWorld(Input::GetMousePos());
    m_pathFinder.FindPath(debugGuard->GetPos(), goalWorld, m_debugPath);
    debugGuard->SetPath(m_debugPath);*/
}

void GameScene::UpdateGuardChase()
{
    m_chaseRepathRemaining -= fDT;
    if (m_chaseRepathRemaining > 0.f)
        return;

    constexpr float repathInterval = 0.1f;
    constexpr float jackRunSpeed = 250.f;
    constexpr float chaseSpeed = 260.f;
    m_chaseRepathRemaining = repathInterval;

    const Vec2 jackPos = m_jack->GetPos();
    for (const auto& object : GetObjects(Layer::Enemy))
    {
        auto* guard = dynamic_cast<Guard*>(object.get());
        if (guard == nullptr || !guard->IsActive() || guard->IsDead())
            continue;

        guard->SetMoveSpeed(chaseSpeed);

        std::vector<Vec2> path;
        if (m_pathFinder.FindPath(guard->GetPos(), jackPos, path))
            path.push_back(jackPos);

        guard->SetPath(path);
    }
    m_jack->SetMoveSpeed(jackRunSpeed);
}

void GameScene::OnRender(HDC hdc)
{
    bool returnFlag;
    JackSightRender(hdc, returnFlag);

    const int requiredMoney = m_totalMoney / 2 + m_totalMoney % 2;
    if (m_totalMoney > 0 && m_collectedMoney >= requiredMoney &&
        m_activeCam != nullptr)
    {
        const Vec2 escapeScreenPos = m_activeCam->WorldToScreen(m_escapePos);
        const Vec2 labelPos = {
            std::clamp(escapeScreenPos.x, 90.f, WINDOW_WIDTH - 90.f),
            std::clamp(escapeScreenPos.y - 36.f, 16.f, WINDOW_HEIGHT - 16.f)
        };
        if (escapeScreenPos.x >= 0.f && escapeScreenPos.x <= WINDOW_WIDTH &&
            escapeScreenPos.y >= 0.f && escapeScreenPos.y <= WINDOW_HEIGHT)
        {
            GDISelector fontSelector(hdc, FontType::DefaultSmall);
            Utils::DrawTextColorBox(hdc,
                labelPos,
                { 180.f, 32.f }, L"탈출하는 곳",
                RGB(255, 255, 0));
        }
    }

    if (returnFlag)
        return;

    //RenderPathGrid(hdc); //test
    //RenderDebugPath(hdc); //test 2
}
void GameScene::JackSightRender(HDC hdc, bool& returnFlag)
{
    returnFlag = true;
    if (m_isChasing || m_viewMode != ViewMode::Jack ||
        m_player == nullptr || m_jack == nullptr || m_map == nullptr)
        return;

    HRGN brightRgn = BuildJackSightRegionFinal(0.f);
    HRGN middleRgn = BuildJackSightRegionFinal(25.f);
    HRGN outerRgn = BuildJackSightRegionFinal(50.f);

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

HRGN GameScene::BuildJackSightRegionFinal(float surfaceDepth) const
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

void GameScene::UpdateJackSightCache()
{
    if (m_jack == nullptr || m_map == nullptr)
    {
        m_jackSightWorldPoints.clear();
        m_jackNearSightWorldPoints.clear();
        return;
    }

    constexpr float SIGHT_RADIUS = 100.f;
    constexpr int NEAR_STEP_COUNT = 90;
    constexpr float FLASHLIGHT_DISTANCE = 500.f;
    constexpr float FLASHLIGHT_ANGLE = 60.f;
    constexpr int FLASHLIGHT_STEP_COUNT = 40;

    const Vec2 origin = m_jack->GetPos();
    m_jackNearSightWorldPoints = SightBuilder::Build(
        origin,
        180.f,
        360.f,
        SIGHT_RADIUS,
        NEAR_STEP_COUNT,
        m_jackCollider);

    if (!m_jack->IsFlashlightEquipped())
    {
        m_jackSightWorldPoints.clear();
        return;
    }

    m_jackSightWorldPoints = SightBuilder::Build(
        origin,
        m_jack->GetAngle() + 90.f,
        FLASHLIGHT_ANGLE,
        FLASHLIGHT_DISTANCE,
        FLASHLIGHT_STEP_COUNT,
        m_jackCollider);
}
std::vector<POINT> GameScene::BuildJackSightPolygon(float surfaceDepth) const
{
    std::vector<POINT> points;

    if (m_player == nullptr || m_jack == nullptr || m_map == nullptr)
        return points;

    constexpr float SIGHT_DISTANCE = 500.f;
    const Vec2 origin = m_jack->GetPos();
    const std::vector<Vec2>& worldPoints = m_jackSightWorldPoints;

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
    const Vec2 origin = m_jack->GetPos();
    const std::vector<Vec2>& worldPoints = m_jackNearSightWorldPoints;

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

    for (const auto& object : GetObjects(Layer::Enemy))
    {
        if (auto* guard = dynamic_cast<Guard*>(object.get()))
            guard->SetCamera(m_activeCam);
    }

    for (Valuable* valuable : m_valuables)
    {
        valuable->SetCamera(m_activeCam);
    }
}

void GameScene::RenderPathGrid(HDC hdc)
{
    if (m_map == nullptr || m_activeCam == nullptr)
        return;

    const TileMapData& mapData = m_map->GetTileMapData();

    HPEN walkablePen = ::CreatePen(
        PS_SOLID, 1, RGB(0, 255, 0));

    HPEN blockedPen = ::CreatePen(
        PS_SOLID, 1, RGB(255, 0, 0));

    HPEN oldPen = static_cast<HPEN>(
        ::SelectObject(hdc, walkablePen));

    HBRUSH oldBrush = static_cast<HBRUSH>(
        ::SelectObject(hdc, ::GetStockObject(NULL_BRUSH)));

    for (int row = 0; row < mapData.GetRows(); ++row)
    {
        for (int column = 0; column < mapData.GetColumns(); ++column)
        {
            const Vec2 worldLeftTop = {
                static_cast<float>(column * mapData.GetTileWidth()),
                static_cast<float>(row * mapData.GetTileHeight())
            };

            const Vec2 worldRightBottom = {
                static_cast<float>((column + 1) * mapData.GetTileWidth()),
                static_cast<float>((row + 1) * mapData.GetTileHeight())
            };

            const Vec2 screenLeftTop =
                m_activeCam->WorldToScreen(worldLeftTop);

            const Vec2 screenRightBottom =
                m_activeCam->WorldToScreen(worldRightBottom);

            const bool walkable =
                m_pathFinder.IsWalkable(column, row);

            ::SelectObject(
                hdc, walkable ? walkablePen : blockedPen);

            ::Rectangle(
                hdc,
                static_cast<int>(screenLeftTop.x) + 1,
                static_cast<int>(screenLeftTop.y) + 1,
                static_cast<int>(screenRightBottom.x) - 1,
                static_cast<int>(screenRightBottom.y) - 1);
        }
    }

    ::SelectObject(hdc, oldBrush);
    ::SelectObject(hdc, oldPen);

    ::DeleteObject(blockedPen);
    ::DeleteObject(walkablePen);
}

void GameScene::RenderDebugPath(HDC hdc)
{
    if (m_activeCam == nullptr || m_debugPath.empty())
        return;

    HBRUSH brush = ::CreateSolidBrush(RGB(255, 220, 0));
    if (brush == nullptr)
        return;

    for (const Vec2& worldPoint : m_debugPath)
    {
        const Vec2 screenPoint = m_activeCam->WorldToScreen(worldPoint);
        const LONG x = static_cast<LONG>(screenPoint.x);
        const LONG y = static_cast<LONG>(screenPoint.y);

        const RECT marker = { x - 4, y - 4, x + 4, y + 4 };
        ::FillRect(hdc, &marker, brush);
    }

    ::DeleteObject(brush);
}

Guard& GameScene::CreateGuard(int column, int row)
{
    Guard* guard = AddObject<Guard>(Layer::Enemy);
    guard->SetPos(m_pathFinder.CellToWorld(column, row));
    guard->SetSize({ 40.f, 40.f });
    guard->SetCamera(m_activeCam);
    return *guard;
}

void GameScene::SetGuardPatrol(Guard& guard, const std::vector<POINT>& destinations)
{
    const Vec2 start = guard.GetPos();

    std::vector<Vec2> patrolPath;
    std::vector<Vec2> segment;
    Vec2 from = start;

    for (std::size_t i = 0; i <= destinations.size(); ++i)
    {
        const Vec2 destination = i < destinations.size()
            ? m_pathFinder.CellToWorld(destinations[i].x, destinations[i].y)
            : start;

        if (!m_pathFinder.FindPath(from, destination, segment))
            return;

        patrolPath.insert(patrolPath.end(), segment.begin(), segment.end());
        from = destination;
    }

    guard.SetPath(patrolPath, true);
}

bool GameScene::CanEscape() const
{
    if (m_jack == nullptr || m_totalMoney <= 0)
        return false;

    const int requiredMoney = m_totalMoney / 2 + m_totalMoney % 2;
    if (m_collectedMoney < requiredMoney)
        return false;

    constexpr float escapeRadius = 32.f;
    const Vec2 offset = m_jack->GetPos() - m_escapePos;
    return offset.LengthSquared() <= escapeRadius * escapeRadius;
}