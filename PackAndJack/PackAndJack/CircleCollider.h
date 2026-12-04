#pragma once
#include "Collider.h"
// 원은 돌아도 달라지는거 없음
class CircleCollider : public Collider
{
public:
	CircleCollider(float radius = 0.f);
	float GetRadius() const;
private:
	float m_radius;
};