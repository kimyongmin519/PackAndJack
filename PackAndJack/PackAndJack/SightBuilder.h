#pragma once
#include "Vec2.h"
#include <vector>

namespace SightBuilder
{
	struct ViewCastInfo
	{
		bool hit = false;
		Vec2 point = {};
		float distance = 0.f;
		float angle = 0.f;
	};

	struct EdgeInfo
	{
		Vec2 pointA = {};
		Vec2 pointB = {};
	};

	ViewCastInfo CastView(Vec2 origin, float angle, float maxDistance);
	EdgeInfo FindEdge(Vec2 origin, const ViewCastInfo& first,
		const ViewCastInfo& second,float maxDistance,int iterations,float distanceThreshold);
	std::vector<Vec2> Build(Vec2 origin, float lookAngle,
		float viewAngle, float maxDistance, int stepCount);
}

