#include "pch.h"
#include "GameMap.h"
#include "Camera.h"
#include "ResourceManager.h"
#include "Texture.h"
#include "Core.h"
#include "Scene.h"
#include "BoxCollider.h"

GameMap::GameMap()
{
    m_texture =GET_SINGLE(ResourceManager)->GetTexture(L"TutorialTileset");
}

GameMap::~GameMap()
{
    ReleaseRenderCache();
}

bool GameMap::Load(const fs::path& filePath)
{
    ReleaseRenderCache();

    if (m_texture == nullptr)
        return false;

    if (!m_tileMapdata.Load(filePath))
        return false;

    return BuildRenderCache();
}

void GameMap::Render(HDC hdc)
{
    if (m_hRenderCacheDC == nullptr || m_camera == nullptr)
        return;

    //카메라가 보는 월드 영역을 가져온다.
    Vec2 viewLeftTop = m_camera->GetViewLeftTop();
    Vec2 viewSize = m_camera->GetViewSize();

    //왼쪽 부분은 0을 넘지 않게.
    int srcLeft = std::max(0, (int)std::floor(viewLeftTop.x));
    int srcTop = std::max(0, (int)std::floor(viewLeftTop.y));

    //오른쪽 부분은 캐시된 영역을 넘지않게.
    int srcRight = std::min(m_cacheWidth,(int)std::ceil(viewLeftTop.x + viewSize.x));
    int srcBottom = std::min(m_cacheHeight,(int)std::ceil(viewLeftTop.y + viewSize.y));

    if (srcLeft >= srcRight || srcTop >= srcBottom)
        return;

    Vec2 screenLeftTop  =m_camera->WorldToScreen(Vec2{ srcLeft, srcTop });
    Vec2 screenRightBottom = m_camera->WorldToScreen(Vec2{ srcRight, srcBottom });

    //계산된 결과를 전부 반올림한다. (정수화)
    int left = (int)std::lround(screenLeftTop.x);
    int top = (int)std::lround(screenLeftTop.y);
    int right = (int)std::lround(screenRightBottom.x);
    int bottom = (int)std::lround(screenRightBottom.y);

    ::StretchBlt( //앞에 WorldToScreen에서 카메라의 줌 배율을 적용시키기 때문에 스트래치 블릿으로
        hdc,
        left, top, right - left, bottom - top,
        m_hRenderCacheDC,
        srcLeft, srcTop,srcRight - srcLeft,srcBottom - srcTop,
        SRCCOPY);
}

int GameMap::CreateColliders(Scene& scene)
{
    int tileWidth = m_tileMapdata.GetTileWidth();
    int tileHeight = m_tileMapdata.GetTileHeight();

    if (tileWidth <= 0 || tileHeight <= 0)
        return 0;

    int createdCount = 0;

    for (int layerIdx = 0; layerIdx < static_cast<int>(TileLayer::END); ++layerIdx)
    {
        TileLayer layer = static_cast<TileLayer>(layerIdx);

        for (int row = 0; row < m_tileMapdata.GetRows(); ++row)
        {
            for (int column = 0; column < m_tileMapdata.GetColumns(); ++column)
            {
                const TileCell* cell = m_tileMapdata.GetCell(layer, column, row);

                if (cell == nullptr || cell->tileId < 0 || !cell->hasCollision)
                    continue;

                Object* obstacle = scene.AddObject<Object>(Layer::Obstacle);

                Vec2 size = { tileWidth, tileWidth };
                Vec2 center = { column * tileWidth + (tileWidth * 0.5f),
                                row * tileHeight + tileHeight * 0.5f
                };

                obstacle->SetPos(center);
                obstacle->SetSize(size);

                BoxCollider* collider = obstacle->AddComponent<BoxCollider>(size);
                collider->SetTrigger(false);
                ++createdCount;
            }
        }
    }

    return createdCount;
}

//기존 캐시 정리 함수
void GameMap::ReleaseRenderCache()
{
    if (m_hRenderCacheDC == nullptr || m_hOldRenderCacheBitmap == nullptr)
    {
        return;
    }

    ::SelectObject(m_hRenderCacheDC, m_hOldRenderCacheBitmap);
    ::DeleteObject(m_hRenderCacheBitmap);
    ::DeleteDC(m_hRenderCacheDC);

    m_hRenderCacheDC = nullptr;
    m_hRenderCacheBitmap = nullptr;
    m_hOldRenderCacheBitmap = nullptr;

    m_cacheWidth = 0;
    m_cacheHeight = 0;
}

bool GameMap::BuildRenderCache()
{
    ReleaseRenderCache(); //먼저 정리 후 다시 만들기

    if (m_texture == nullptr)
        return false;

    int tileWidth = m_tileMapdata.GetTileWidth();
    int tileHeight = m_tileMapdata.GetTileHeight();

    int worldWidth = m_tileMapdata.GetWorldWidth();
    int worldHeight = m_tileMapdata.GetWorldHeight();

    if (tileWidth <= 0 || tileHeight <= 0 || worldWidth <= 0 || worldHeight <= 0)
        return false;

    int tilesetColumns = m_texture->GetWidth() / tileWidth;
    int tilesetRows = m_texture->GetHeight() / tileHeight;

    if (tilesetColumns <= 0 || tilesetRows <= 0)
        return false;

    HDC mainDC = GET_SINGLE(Core)->GetMainDC();

    m_hRenderCacheDC = ::CreateCompatibleDC(mainDC);

    if (m_hRenderCacheDC == nullptr)
        return false;

    m_hRenderCacheBitmap = ::CreateCompatibleBitmap(mainDC, worldWidth, worldHeight);

    if (m_hRenderCacheBitmap == nullptr)
    {
        ReleaseRenderCache();
        return false;
    }

    m_hOldRenderCacheBitmap = (HBITMAP)::SelectObject(m_hRenderCacheDC, m_hRenderCacheBitmap);

    // 선택 실패 시 원래 비트맵은 저장되지 않은 상태
    if (m_hOldRenderCacheBitmap == nullptr || m_hOldRenderCacheBitmap == (HBITMAP)HGDI_ERROR)
    {
        m_hOldRenderCacheBitmap = nullptr;
        ReleaseRenderCache();
        return false;
    }

   
    RECT area = { 0, 0, worldWidth, worldHeight }; // 빈칸의 배경까지 포함한 불투명 맵 이미지로 합성

    HBRUSH backgroundBrush = GET_SINGLE(ResourceManager)->GetBrush(BrushType::BGBrush);

    if (!::FillRect(m_hRenderCacheDC, &area, backgroundBrush))
    {
        ReleaseRenderCache();
        return false;
    }

    for (int layerIndex = 0;
        layerIndex < static_cast<int>(TileLayer::END);
        ++layerIndex) //모든 레이어 횐
    {
        TileLayer layer = static_cast<TileLayer>(layerIndex);

        for (int row = 0; row < m_tileMapdata.GetRows(); ++row) //행 순회
        {
            for (int column = 0; column < m_tileMapdata.GetColumns(); ++column) //열 순회
            {
                const TileCell* cell = m_tileMapdata.GetCell(layer, column, row);

                if (cell == nullptr || cell->tileId < 0)
                    continue;

                int tileId = cell->tileId;

                if (tileId >= tilesetColumns * tilesetRows)
                    continue;

                //타일셋 텍스쳐에서 어딜 가져올지 구한다
                int srcX = (tileId % tilesetColumns) * tileWidth;
                int srcY =  (tileId / tilesetColumns) * tileHeight;

                //반대로 이건 대상 텍스쳐에 어디에 놓을지
                int dstX = column * tileWidth;
                int dstY = row * tileHeight;

                ::TransparentBlt(m_hRenderCacheDC,
                    dstX, dstY, tileWidth, tileHeight,
                    m_texture->GetTextureDC(), //원본 타일셋
                    srcX, srcY, tileWidth, tileHeight,
                    RGB(255, 0, 255));
            }
        }
    }

    //완성한 이미지 기록
    m_cacheWidth = worldWidth;
    m_cacheHeight = worldHeight; 

    return true;
}

//받은 월드 좌표에 있는 타일이 벽인지 검사하는 함수.
bool GameMap::BlockSight(Vec2 worldPosition)
{
    const int tileWidth = m_tileMapdata.GetTileWidth();
    const int tileHeight = m_tileMapdata.GetTileHeight();

    if (tileWidth <= 0 || tileHeight <= 0)
        return true;

    const int column = static_cast<int>(std::floor(worldPosition.x / tileWidth));
    const int row = static_cast<int>(std::floor(worldPosition.y / tileHeight));

    //맵 바깥도 시야를 막는다.
    if (column < 0 || column >= m_tileMapdata.GetColumns() ||
        row < 0 || row >= m_tileMapdata.GetRows())
        return true;

    for (int i = 0; i < static_cast<int>(TileLayer::END); ++i)
    {
        const TileCell* cell = m_tileMapdata.GetCell(
            static_cast<TileLayer>(i), column, row);

        if (cell != nullptr && cell->tileId >= 0 &&
            cell->hasCollision)
            return true;
    }

    return false;
}
