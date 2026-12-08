#include "pch.h"
#include "SightBuilder.h"
#include "TileRaycast.h"

SightBuilder::ViewCastInfo SightBuilder::CastView(const TileMapData& map, Vec2 origin, float angle, float maxDistance)
{
	const float radian = DegToRad(angle);
	const Vec2 direction = { std::cos(radian),std::sin(radian) };

	const TileRaycastHit hit = TileRaycast::RayCast(map, origin, direction, maxDistance);

	ViewCastInfo result;
	result.hit = hit.hit;
	result.point = hit.point;
	result.distance = hit.distance;
	result.angle = angle;
	
	return result;
}

SightBuilder::EdgeInfo SightBuilder::FindEdge(const TileMapData& map, Vec2 origin, const ViewCastInfo& first,
	const ViewCastInfo& second, float maxDistance, int iterations, float distanceThreshold)
{
	float firstAngle = first.angle;
	float secondAngle = second.angle;

	EdgeInfo edge;
	edge.pointA = first.point;
	edge.pointB = second.point;

	for (int i = 0; i < iterations; ++i)
	{
		const float middleAngle = (firstAngle + secondAngle) * 0.5f;
		
		const ViewCastInfo middle = CastView(map, origin, middleAngle, maxDistance); //중간 각도로 레이를 쏜다.
		const bool distanceExceeded = std::abs(first.distance - middle.distance) > distanceThreshold; //첫 레이 거리와 중간 거리가 비슷한지 검사.

		if (middle.hit == first.hit && !distanceExceeded)
		{
			firstAngle = middleAngle;
			edge.pointA = middle.point;
		}
		else
		{
			secondAngle = middleAngle;
			edge.pointB = middle.point;
		}
	}

	return edge;
}

std::vector<Vec2> SightBuilder::Build(const TileMapData& map, Vec2 origin, float lookAngle,
	float viewAngle, float maxDistance, int stepCount)
{
	std::vector<Vec2> points;

	if (stepCount <= 0 || viewAngle <= 0.f || maxDistance <= 0.f)
		return points;

	constexpr int EDGE_ITERATIONS = 4;
	constexpr float EDGE_DISTANCE_THRESHOLD = 32.f;


}
