#pragma once
#include "Collider.h"

// 박스 (각 없으면 AABB, 있으면 OBB)
class BoxCollider : public Collider
{
public:
	BoxCollider(Vec2 size = {});
	Vec2 GetSize() const;
private:
	Vec2 m_size;
};