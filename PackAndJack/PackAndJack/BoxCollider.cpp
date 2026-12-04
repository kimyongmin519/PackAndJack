#include "pch.h"
#include "BoxCollider.h"
#include "Object.h"
BoxCollider::BoxCollider(Vec2 size)
	: Collider(ColliderType::Box)
	, m_size(size)
{
}

Vec2 BoxCollider::GetSize() const
{
	//::IntersectRect();
	// 콜라이더 사이즈 정했으면 그걸로
	if (m_size.x > 0.f && m_size.y > 0.f)
		return m_size;
	return GetOwner()->GetSize();
}
