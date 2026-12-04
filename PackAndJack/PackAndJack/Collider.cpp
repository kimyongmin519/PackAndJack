#include "pch.h"
#include "Collider.h"
#include "Object.h"
#include "CollisionManager.h"
#include "CircleCollider.h"
#include "BoxCollider.h"
Collider::Collider(ColliderType type)
	: m_type(type)
	, m_id(m_nextId++)
{
	GET_SINGLE(CollisionManager)->Register(this);
}

Collider::~Collider()
{
	GET_SINGLE(CollisionManager)->Unregister(this);
}

void Collider::Render(HDC hdc)
{
	if (!m_show)
		return;
	GDISelector pen(hdc, m_touchCount > 0 ? PenType::Red : PenType::Green);
	GDISelector brush(hdc, BrushType::Hollow);
	//GDISelector font(hdc, FontType::Title);

	Vec2 center = GetCenter();
	if (m_type == ColliderType::Circle)
	{
		float radius = static_cast<CircleCollider*>(this)->GetRadius();
		Utils::DrawEllipse(hdc, center, { radius * 2.f, radius * 2.f });
		return;
	}

	// 박스
	float rad = DegToRad(GetAngle());
	Vec2 half = static_cast<BoxCollider*>(this)->GetSize() / 2.f;
	// 중심 기준 네 모서리를 돌리고 중심만큼 옮긴다
	Vec2 lt = center + Vec2{ -half.x, -half.y }.Rotated(rad);
	Vec2 rt = center + Vec2{ half.x, -half.y }.Rotated(rad);
	Vec2 rb = center + Vec2{ half.x,  half.y }.Rotated(rad);
	Vec2 lb = center + Vec2{ -half.x,  half.y }.Rotated(rad);
	// 순서대로 이어야 사각형이 된다: 왼위 , 오위 , 오아래 , 왼아래
	POINT pts[4] = { { (LONG)lt.x, (LONG)lt.y }, { (LONG)rt.x, (LONG)rt.y },
					 { (LONG)rb.x, (LONG)rb.y }, { (LONG)lb.x, (LONG)lb.y } };
	::Polygon(hdc, pts, 4);

}

Vec2 Collider::GetCenter() const
{
	Object* owner = GetOwner();
	return owner->GetPos() + m_offset.Rotated(DegToRad(owner->GetAngle()));
}

float Collider::GetAngle() const
{
	return GetOwner()->GetAngle();
}