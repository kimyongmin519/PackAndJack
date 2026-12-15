#include "pch.h"
#include "Raycast.h"
#include "CircleCollider.h"
#include "BoxCollider.h"

bool Raycast::RayCastCircle(Vec2 origin, Vec2 dir, float maxDistance, CircleCollider* collider, RaycastHit& hit)
{
	hit = {};

	if (collider == nullptr || maxDistance <= 0 || dir.LengthSquared() <= 0.0001f)
		return false;

	dir = dir.Normalized();

	const Vec2 center = collider->GetCenter();
	const float radius = collider->GetRadius();

	const Vec2 toCenter = center - origin;

	const float projectedDistance = toCenter.Dot(dir);

	//직선에서 원 중심까지의 수직 벡터
	const Vec2 perpendicular = toCenter - (dir * projectedDistance); 
	const float perpendicularSquared = perpendicular.LengthSquared();
	const float radiusSquared = radius * radius;

	//수직이 반지름보다 길면 충돌 안했다는것. 이걸로 충돌 판별을 일단 낸다
	if (perpendicularSquared > radiusSquared)
		return false;


	//피타고라스를 통해 현의 반의 길이를 구한다.
	const float halfChord = std::sqrt(radiusSquared - perpendicularSquared);
	//그럼 이게 origin에서부터 진입점까지의 거리가 되는겨임.
	float distance = projectedDistance - halfChord;

	//진입점이 뒤쪽이면 앞쪽을 검사
	if (distance < 0.f)
		distance = projectedDistance + halfChord;
	//출구점도 뒤쪽이거나 최대거리보다 크면 겟아웃
	if (distance < 0.f || distance > maxDistance)
		return false;

	hit.collider = collider;
	hit.distance = distance;
	hit.point = origin + (dir * distance);
	hit.normal = (hit.point - center).Normalized();

	return true;
}

//AABB
bool Raycast::RayCastBox(Vec2 origin, Vec2 dir, float maxDistance, BoxCollider* collider, RaycastHit& hit)
{
	hit = {};

	if (collider == nullptr || maxDistance <= 0 || dir.LengthSquared() <= 0.0001f)
		return false;
	
	dir = dir.Normalized();

	const Vec2 center = collider->GetCenter();
	const Vec2 halfSize = collider->GetSize() / 2.f;

	//레프트 탑, 라이트 바텀
	const Vec2 minPoint = center - halfSize;
	const Vec2 maxPoint = center + halfSize;
	
	float enterX = -FLT_MAX;
	float exitX = FLT_MAX;

	if (std::fabs(dir.x) <= FLT_EPSILON)
	{
		//x 이동이 없는 x 범위 밖이라 아무리 진행해도 방향이 없으니 박스에 도달할 수 없다.
		if (origin.x < minPoint.x || origin.x > maxPoint.x)
			return false;
	}
	else
	{
		enterX = (minPoint.x - origin.x) / dir.x;
		exitX = (maxPoint.x - origin.x) / dir.x;

		if (enterX > exitX)
			std::swap(enterX, exitX);
	}

	float enterY = -FLT_MAX;
	float exitY = FLT_MAX;

	if (std::fabs(dir.y) <= FLT_EPSILON)
	{
		//Y도 X랑 똑같은 이유로.
		if (origin.y < minPoint.y || origin.y > maxPoint.y)
			return false;
	}
	else
	{
		enterY = (minPoint.y - origin.y) / dir.y;
		exitY = (maxPoint.y - origin.y) / dir.y;

		if (enterY > exitY)
			std::swap(enterY, exitY);
	}

	const float enterDistance = std::max(enterX, enterY);
	const float exitDistance = std::min(exitX, exitY);

	
	//진임점이 이탈점보다 커버리면 죽됨
	if (enterDistance > exitDistance)
		return false;

	//출발점보다 진입점이 더 뒤에 있다면 (안에서 쐈다면)
	const bool useExitDistance = enterDistance < 0;
	const float distance = useExitDistance ? exitDistance : enterDistance;

	if (distance < 0 || distance > maxDistance)
		return false;

	//값 넣는 부분
	hit.collider = collider;
	hit.distance = distance;
	hit.point = origin + dir * distance;

	//충돌 교점이 X경계인지 Y경계인지 + 모서리에 닿으면 y를 선택.
	bool hitXAxis = useExitDistance
		? exitX < exitY
		: enterX > enterY;

	//먼저 닿은 면의 바깥쪽 법선을 구한다.
	if (hitXAxis)
	{
		hit.normal = {(dir.x > 0 ? -1 : 1), 0 };
	}
	else
	{
		hit.normal = { 0, (dir.y > 0 ? -1 : 1) };
	}

	//나가는 면은 먼저 닿은 면 법선의 반대 법선.
	if (useExitDistance)
		hit.normal = -hit.normal;

	return true;
}
