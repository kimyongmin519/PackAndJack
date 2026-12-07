#pragma once
#include "Vec2.h"

class TileMapData;

struct TileRaycastHit
{
	bool hit = false;
	Vec2 point = {};
	float distance = 0.f;
};

namespace TileRaycast
{
	bool BlocksSight(const TileMapData& map, Vec2 worldPosition); //해당 월드 좌표가 장애물 또는 맵 바깥인지 검사하는 용도.
	TileRaycastHit RayCast(const TileMapData& map, Vec2 origin, Vec2 direction, float maxDistance); //걍 유니티 레이 캐스트
}
