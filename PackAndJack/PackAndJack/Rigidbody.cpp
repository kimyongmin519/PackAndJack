#include "pch.h"
#include "Rigidbody.h"
#include "Object.h"

void Rigidbody::FixedUpdate(float dt)
{
	// fixedupdate-> resolve
	bool grounded = m_grounded;
	m_grounded = false;

	// 키네마틱은 무시
	if (m_isKinematic)
	{
		m_force = {};
		return;
	}

	// 힘 -> 가속도 -> 속도
	Vec2 accel = m_force / m_mass;
	m_velocity += accel * dt;

	if (m_useGravity)
		m_velocity += m_gravity * dt;

	// 마찰력 적용
	if (grounded)
	{
		float t = std::min(m_friction * dt, 1.f);
		m_velocity.x = std::lerp(m_velocity.x, 0.f, t);
	}
	// 공중 감속
	float t = std::min(m_airDrag * dt, 1.f);
	m_velocity.x = std::lerp(m_velocity.x, 0.f, t);
	m_velocity.y = std::lerp(m_velocity.y, 0.f, t);

	// 속도 제한
	m_velocity.x = std::clamp(m_velocity.x, -m_maxVelocity.x, m_maxVelocity.x);
	m_velocity.y = std::clamp(m_velocity.y, -m_maxVelocity.y, m_maxVelocity.y);

	// 속 x 시 나왔으니 이걸로 거 반영
	GetOwner()->Translate(m_velocity * dt);

	// 힘이 계속 쌓이지 않도록 비운다.
	m_force = {};
}
