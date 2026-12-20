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
    m_texture =GET_SINGLE(ResourceManager)->GetTexture(L"Store_Tileset");
}

GameMap::~GameMap()
{
    ReleaseRenderCache();
}

bool GameMap::Load(const fs::path& filePath)
{
    ReleaseRenderCache();
    if (m_texture == nullptr)
    {
        return false;
    }

    if (!m_tileMapdata.Load(filePath))
    {
        return false;
    }

    return BuildRenderMapCache();
}

void GameMap::Render(HDC hdc)
{
    if (m_hRenderCacheDC == nullptr || m_camera == nullptr)
        return;

    //카메라가 보는 월드 영역을 가져온다.
    Vec2 viewLeftTop = m_camera->GetViewLeftTopWorld();
    Vec2 viewSize = m_camera->GetViewSize();

    //소수점 범위도 빠짐없이 포함하기 위해 내림
    int srcLeft = std::max(0, (int)std::floor(viewLeftTop.x));
    int srcTop = std::max(0, (int)std::floor(viewLeftTop.y));

    //여긴 올림
    int srcRight = std::min(m_cacheWidth,(int)std::ceil(viewLeftTop.x + viewSize.x));
    int srcBottom = std::min(m_cacheHeight,(int)std::ceil(viewLeftTop.y + viewSize.y));

    if (srcLeft >= srcRight || srcTop >= srcBottom)
        return;

    Vec2 screenLeftTop  =m_camera->WorldToScreen(Vec2{ srcLeft, srcTop });
    Vec2 screenRightBottom = m_camera->WorldToScreen(Vec2{ srcRight, srcBottom });

    //계산된 결과를 전부 반올림.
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
    const int tileWidth = m_tileMapdata.GetTileWidth();
    const int tileHeight = m_tileMapdata.GetTileHeight();
    const int columns = m_tileMapdata.GetColumns();
    const int rows = m_tileMapdata.GetRows();

    if (tileWidth <= 0 || tileHeight <= 0 || columns <= 0 || rows <= 0)
        return 0;

    int createdCount = 0;
    const size_t cellCount = static_cast<size_t>(columns) * rows;

    for (int layerIdx = 0; layerIdx < static_cast<int>(TileLayer::END); ++layerIdx)
    {
        const TileLayer layer = static_cast<TileLayer>(layerIdx);
        std::vector<bool> visited(cellCount, false);

        const auto isCollidable = [&](int column, int row)
        {
            const TileCell* cell = m_tileMapdata.GetCell(layer, column, row);
            return cell != nullptr && cell->tileId >= 0 && cell->hasCollision;
        };

        for (int row = 0; row < rows; ++row)
        {
            for (int column = 0; column < columns; ++column)
            {
                const size_t startIndex = static_cast<size_t>(row) * columns + column;
                if (visited[startIndex] || !isCollidable(column, row))
                    continue;

                int rectangleWidth = 1;
                while (column + rectangleWidth < columns)
                {
                    const size_t index = startIndex + rectangleWidth;
                    if (visited[index] || !isCollidable(column + rectangleWidth, row))
                        break;
                    ++rectangleWidth;
                }

                int rectangleHeight = 1;
                while (row + rectangleHeight < rows)
                {
                    bool canExtend = true;
                    for (int x = 0; x < rectangleWidth; ++x)
                    {
                        const size_t index =
                            static_cast<size_t>(row + rectangleHeight) * columns + column + x;
                        if (visited[index] || !isCollidable(column + x, row + rectangleHeight))
                        {
                            canExtend = false;
                            break;
                        }
                    }

                    if (!canExtend)
                        break;

                    ++rectangleHeight;
                }

                for (int y = 0; y < rectangleHeight; ++y)
                {
                    for (int x = 0; x < rectangleWidth; ++x)
                    {
                        const size_t index =
                            static_cast<size_t>(row + y) * columns + column + x;
                        visited[index] = true;
                    }
                }

                Object* obstacle = scene.AddObject<Object>(Layer::Obstacle);
                const Vec2 size = {
                    static_cast<float>(rectangleWidth * tileWidth),
                    static_cast<float>(rectangleHeight * tileHeight)
                };
                const Vec2 center = {
                    column * static_cast<float>(tileWidth) + size.x * 0.5f,
                    row * static_cast<float>(tileHeight) + size.y * 0.5f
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

bool GameMap::DrawFlipedTile(const TileCell& cell, int srcX, int srcY, int dstX, int dstY)
{
    int tileWidth = m_tileMapdata.GetTileWidth();
    int tileHeight = m_tileMapdata.GetTileHeight();

    HDC tileFlipDC = ::CreateCompatibleDC(m_hRenderCacheDC);

    if (tileFlipDC == nullptr)
        return false;

    HBITMAP tileFlipBitmap = ::CreateCompatibleBitmap(
        m_hRenderCacheDC, tileWidth, tileHeight);

    if (tileFlipBitmap == nullptr)
    {
        ::DeleteDC(tileFlipDC);
        return false;
    }

    HBITMAP oldBitmap =
        static_cast<HBITMAP>(::SelectObject(tileFlipDC, tileFlipBitmap));

    int drawX = cell.flipHorizontal ? tileWidth - 1 : 0;
    int drawY = cell.flipVertical ? tileHeight - 1 : 0;
    int drawWidth = cell.flipHorizontal ? -tileWidth : tileWidth;
    int drawHeight = cell.flipVertical ? -tileHeight : tileHeight;

    bool copied = ::StretchBlt(tileFlipDC, drawX, drawY, drawWidth, drawHeight,
        m_texture->GetTextureDC(), srcX, srcY, tileWidth, tileHeight, SRCCOPY);

    bool drawn = false;

    if (copied)
    {
        drawn = ::TransparentBlt(m_hRenderCacheDC
            ,dstX, dstY, tileWidth, tileHeight,
            tileFlipDC,0, 0, tileWidth, tileHeight
            ,RGB(255, 0, 255));
    }

    ::SelectObject(tileFlipDC, oldBitmap);
    ::DeleteObject(tileFlipBitmap);
    ::DeleteDC(tileFlipDC);

    return drawn != false;
}

bool GameMap::BuildRenderMapCache()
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

               
                int srcX = (tileId % tilesetColumns) * tileWidth; //타일셋 텍스쳐에서 어딜 가져올지 구한다.
                int srcY =  (tileId / tilesetColumns) * tileHeight;

                int dstX = column * tileWidth; //반대로 이건 대상 텍스쳐에 어디에 놓을지
                int dstY = row * tileHeight;

                bool drawn = false;

                if (cell->flipHorizontal || cell->flipHorizontal)
                {
                    drawn = DrawFlipedTile(*cell, srcX, srcY, dstX, dstY);
                }
                else
                {
                    drawn = ::TransparentBlt(m_hRenderCacheDC,
                        dstX, dstY, tileWidth, tileHeight,
                        m_texture->GetTextureDC(),
                        srcX, srcY, tileWidth, tileHeight,
                        RGB(255, 0, 255));
                }
                if (!drawn)
                {
                    ReleaseRenderCache();
                    cout << "DRawFlipedTile쪽에서 문제가 있따";
                    return false;
                }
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
