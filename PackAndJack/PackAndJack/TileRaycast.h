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
	bool BlockSight(const TileMapData& map, Vec2 worldPosition);
	TileRaycastHit Cast(const TileMapData& map, Vec2 origin, Vec2 direction, float maxDistance);
}
