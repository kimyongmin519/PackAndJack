#pragma once
#include "Vec2.h"

class Collider;
struct RaycastHit
{
	Collider* collider = nullptr;

	Vec2 point = {};
	Vec2 normal = {};

	float distance = 0;
};
