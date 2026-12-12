#pragma once
#include "Vec2.h"
#include "RaycastHit.h"

class CircleCollider;
namespace Raycast
{
	bool RayCastCircle(Vec2 origin, Vec2 dir, 
		float maxDistance, CircleCollider* collider, RaycastHit& hit);
}
