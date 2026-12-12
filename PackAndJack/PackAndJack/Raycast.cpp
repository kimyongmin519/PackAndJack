#include "pch.h"
#include "Raycast.h"
#include "CircleCollider.h"

bool Raycast::RayCastCircle(Vec2 origin, Vec2 dir, float maxDistance, CircleCollider* collider, RaycastHit& hit)
{
	hit = {};

	if (collider == nullptr || maxDistance <= 0 || dir.LengthSquared() <= 0.0001f)
		return false;

	dir = dir.Normalized();

	const Vec2 center = collider->GetCenter();
	const float radius = collider->GetRadius();

	const Vec2 toCenter = center - origin;

	const float projectedDistance = toCenter.Dot(dir); //

	//직선에서 원 중심까지의 수직 벡터
	const Vec2 perpendicular = toCenter - dir * projectedDistance; 
	const float perpendicularSquared = perpendicular.LengthSquared();

	const float radiusSquared = radius * radius;

	if (perpendicularSquared > radiusSquared)
		return false;

	const float harfChord = std::sqrt(
		std::max(radiusSquared - perpendicularSquared, 0.1f));
	float distance = projectedDistance - harfChord;

	//진입점이 뒤쪽이면 앞쪽을 검사
	if (distance < 0.f)
		distance = projectedDistance + harfChord;
	if (distance < 0.f || distance > maxDistance)
		return false;

	hit.collider = collider;
	hit.distance = distance;
	hit.point = origin + (dir * distance);
	hit.normal = (hit.point - center).Normalized();

	return true;
}
