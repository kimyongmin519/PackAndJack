#include "pch.h"
#include "SightBuilder.h"
#include "CollisionManager.h"

SightBuilder::ViewCastInfo SightBuilder::CastView(Vec2 origin, float angle, float maxDistance, const Collider* ignoreCollider)
{
	const float radian = DegToRad(angle);
	const Vec2 dir = { std::cos(radian),std::sin(radian) };

	const UINT targetLayerMask =
		(1u << static_cast<UINT>(Layer::Obstacle)) |
		(1u << static_cast<UINT>(Layer::Enemy)) |
		(1u << static_cast<UINT>(Layer::Player));

	RaycastHit hit;

	const bool isHit = GET_SINGLE(CollisionManager)
		->Raycast(origin, dir, maxDistance, hit, targetLayerMask, ignoreCollider);

	ViewCastInfo result;
	result.hit = isHit;
	result.angle = angle;

	if (isHit)
	{
		result.point = hit.point;
		result.distance = hit.distance;
	}
	else
	{
		result.point = origin + (dir * maxDistance);
		result.distance = maxDistance;
	}

	return result;
}

//두 광선 사이에서, 벽 때문에 시야가 달라지는 경계를 이분 탐색으로 더 정확히 찾는다.
SightBuilder::EdgeInfo SightBuilder::FindEdge(Vec2 origin, const ViewCastInfo& first,
	const ViewCastInfo& second, float maxDistance, int iterations, float distanceThreshold, const Collider* ignoreCollider)
{
	float firstAngle = first.angle;
	float secondAngle = second.angle;

	EdgeInfo edge;
	edge.pointA = first.point;
	edge.pointB = second.point;

	for (int i = 0; i < iterations; ++i) //반복횟수만큼 검사.
	{
		const float middleAngle = (firstAngle + secondAngle) * 0.5f;
		
		const ViewCastInfo middle = CastView(origin, middleAngle, maxDistance, ignoreCollider); //중간 각도로 레이를 쏜다.
		const bool distanceExceeded = std::abs(first.distance - middle.distance) > distanceThreshold; //첫 레이 거리와 중간 거리가 비슷한지 검사.

		if (middle.hit == first.hit && !distanceExceeded) //첫번째 레이와 충돌도 했으면서 거리도 비슷하면
		{
			firstAngle = middleAngle; //중간 각도와 2번째 각도로 다시 검사하기 위해 값을 변경. (1번째는 비슷하니 2번째 레이를 의심하는거)
			edge.pointA = middle.point; //이 중간각도는 첫번째 각도와 비슷하니 중간 레이의 끝점을 pointA로 저장.
		}
		else
		{
			secondAngle = middleAngle;
			edge.pointB = middle.point;
		}
	}

	return edge;
}

//전체 시야를 스텝 카운트만큼 훑어주고 경계가 애매한 부분은 FindEdge를 호출해준다.
std::vector<Vec2> SightBuilder::Build(Vec2 origin, float lookAngle,
	float viewAngle, float maxDistance, int stepCount, const Collider* ignoreCollider)
{
	std::vector<Vec2> points;

	if (stepCount <= 0 || viewAngle <= 0.f || maxDistance <= 0.f)
		return points;

	constexpr int EDGE_ITERATIONS = 4;
	constexpr float EDGE_DISTANCE_THRESHOLD = 30;

	const float startAngle = lookAngle - viewAngle * 0.5f;
	const float	stepAngle = viewAngle / stepCount;

	points.reserve(static_cast<size_t>(stepCount) + 1);

	ViewCastInfo previous;

	for (int i = 0; i <= stepCount; ++i)
	{
		const float angle = startAngle + stepAngle * i;

		const ViewCastInfo current = CastView(origin, angle, maxDistance, ignoreCollider); //angle로 광선 발사.

		if (i > 0)
		{
			const bool distanceExceeded = 
				std::abs(previous.distance - current.distance) > EDGE_DISTANCE_THRESHOLD; //거리 차이가 기준을 초과했는가?

			const bool needsEdge = previous.hit != current.hit ||
				(previous.hit && current.hit && distanceExceeded); //한 광선만 벽에 충돌한 경우? or 둘다 닿았지만 도착 거리가 크게 차이나는 경우?

			if (needsEdge) //탐색이 필요하다면
			{
				const EdgeInfo edge = FindEdge(
					origin,
					previous,
					current,
					maxDistance,
					EDGE_ITERATIONS,
					EDGE_DISTANCE_THRESHOLD,
					ignoreCollider); //파인드 엣지로 포인트 a,b를 뽑고

				points.push_back(edge.pointA); //중간 레이들로 찾은 두 점을 포인트 벡터에 넣어준다.
				points.push_back(edge.pointB);
			}

		}
		points.push_back(current.point); //이제 이 레이의 끝점도 포인트 목록으로.
		previous = current; //다음 검사를 위해 이 레이를 그전 레이로 (5도씩 검사하고 15도를 검사했다면 다음은 15도와 20도를 검사해야하기 때문에)

	}
	return points;
}
