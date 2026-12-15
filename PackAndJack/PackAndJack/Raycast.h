#pragma once
#include "Vec2.h"
#include "RaycastHit.h"

class CircleCollider;
class BoxCollider;
namespace Raycast
{
	bool RayCastCircle(Vec2 origin, Vec2 dir, 
		float maxDistance, CircleCollider* collider, RaycastHit& hit);

	bool RayCastBox(Vec2 origin, Vec2 dir,
		float maxDistance, BoxCollider* collider, RaycastHit& hit);
}
