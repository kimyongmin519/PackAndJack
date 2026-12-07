#include "pch.h"
#include "TileRaycast.h"
#include "TileMapData.h"
#include <cmath>
#include <limits> //숫자 자료형의 최댓값, 최소값, 무한대 등등의 정보를 제공하는 해더

bool TileRaycast::BlocksSight(const TileMapData & map, Vec2 worldPosition)
{
    //항상 하던 타일 위드, 헤이트 구하고 열행 구하는 작업.
    const int tileWidth = map.GetTileWidth();
    const int tileHeight = map.GetTileHeight();

    if (tileWidth <= 0 || tileHeight <= 0)
        return false;

    const int column = static_cast<int>(std::floor(worldPosition.x / tileWidth));
    const int row = static_cast<int>(std::floor(worldPosition.y / tileHeight));

    if (column < 0 || column >= map.GetColumns() ||
        row < 0 || row >= map.GetRows()) //맵 바깥도 제한.
        return true;

    //모든 타일 레이어에서 벽을 확인.
    for (int i = 0; i < static_cast<int>(TileLayer::END); ++i)
    {
        const TileCell* cell = map.GetCell(static_cast<TileLayer>(i), column, row);

        if (cell != nullptr && cell->tileId >= 0 &&
            cell->hasCollision)
            return true;
    }

    return false;
}

//DDA (디지털 미분 분석기), 작은 증가량을 반복해서 더하며 선 등을 계산하는 알고리즘을 말하며 여기선 격자 탐색 DDA로 말할 수 잇다.
TileRaycastHit TileRaycast::RayCast(const TileMapData& map, Vec2 origin, Vec2 direction, float maxDistance)
{
    TileRaycastHit result;
    result.point = origin; //일단 초기값으로 원래 쏜 위치 넣어두기.

    if (maxDistance <= 0 || direction.LengthSquared() <= 0.00001f)
        return result;

    //시작 위치부터 벽 안이나 맵 밖이면 즉시 마힘.
    if (BlocksSight(map, origin))
    {
        result.hit = true;
        return result;
    }

    direction = direction.Normalized();

    const float tileWidth = static_cast<float>(map.GetTileWidth());
    const float tileHeight = static_cast<float>(map.GetTileHeight());

    int column = static_cast<int>(std::floor(origin.x / tileWidth));
    int row = static_cast<int>(std::floor(origin.y / tileHeight));

    const int stepX = direction.x >= 0.f ? 1 : -1;
    const int stepY = direction.y >= 0.f ? 1 : -1;


    const float infinity = std::numeric_limits<float>::infinity();

    //같은 축의 타일 경계를 연속해서 만나는 거리.
    const float deltaX = direction.x != 0 ? tileWidth / std::abs(direction.x) : infinity;
    const float deltaY = direction.y != 0 ? tileHeight / std::abs(direction.y): infinity;
    //deltaX = 64.f / 0.8f; = 80
    //deltaY = 64.f / 0.6f; = 106.67

    //진행 방향 앞에 있는 첫번째 타일 경계
    const float boundaryX =(stepX > 0 ? column + 1 : column) * tileWidth;
    const float boundaryY = (stepY > 0 ? row + 1 : row) * tileHeight;

    // 시작점에서 각 경계까지 광선을 따라 이동할 거리.
    float nextX = direction.x != 0.f ? (boundaryX - origin.x) / direction.x: infinity;
    float nextY = direction.y != 0.f ? (boundaryY - origin.y) / direction.y: infinity;
    //nextX = (64.f - 32.f) / 0.8f; = 40 
    //nextY = (64.f - 32.f) / 0.6f; = 53.33
    //광선이 x 32경계에 닿을려면 어느정도 길이여야하나?
    //광선이 y 32경계에 닿을려면 어느정도 길이여야하나?

    //next는 다음 경계까지의 거리, delta는 그다음 경계를 준비할 때 더할 간격이라는 것!
    

    //nextX와 nextY 중 가까운 경계를 먼저 넘고, 들어간 타일이 벽인지 확인.
    while (true)
    {
        float distance;

        if (nextX < nextY)
        {
            distance = nextX;
            nextX += deltaX;
            column += stepX;
        }
        else
        {
            distance = nextY;
            nextY += deltaY;
            row += stepY;
        }
         
        if (distance > maxDistance)
            break;
        
        //이번에 들어갈 타일이 벽인지
        Vec2 cellCenter = {
            (column + 0.5f) * tileWidth , (row + 0.5f) * tileHeight
        };

        if (BlocksSight(map, cellCenter))
        {
            result.hit = true;
            result.point = origin + direction * distance;
            result.distance = distance;
            return result;
        }
    }

    // 최대 거리까지 벽이 없었다.
    result.point = origin + direction * maxDistance;
    result.distance = maxDistance;
    return result;
}
