#pragma once
#include "Component.h"

class Rigidbody : public Component
{
public:
	void FixedUpdate(float dt) override;   // 물리 계산 (1/60초마다)
public:
	// 계속 미는 힘 - 
	void AddForce(Vec2 force) { m_force += force; }
	// 순간적인 힘 - 피격 넉백, 점프, 폭발 등
	void AddImpulse(Vec2 impulse) { m_velocity += impulse / m_mass; }
	void SetVelocity(Vec2 velocity) { m_velocity = velocity; }
	const Vec2& GetVelocity() const { return m_velocity; }
public:
	// 0 막기
	void SetMass(float mass) { m_mass = std::max(mass, 0.001f); }
	float GetMass() const { return m_mass; }
	// 바닥에 있을 때 감속
	void SetFriction(float friction) { m_friction = std::max(friction, 0.f); }
	// 공중 감속 (x, y)
	void SetAirDrag(float airDrag) { m_airDrag = std::max(airDrag, 0.f); }
	// 튕김: 0 = 안 튐, 1 = 그대로 튐
	void SetBounce(float bounce) { m_bounce = std::clamp(bounce, 0.f, 1.f); }
	float GetBounce() const { return m_bounce; }

	// 축마다 제한 (낙하 속도 제한 등)
	void SetMaxVelocity(Vec2 maxVelocity) { m_maxVelocity = maxVelocity; }
	void SetGravity(Vec2 gravity) { m_gravity = gravity; }
	void SetUseGravity(bool useGravity) { m_useGravity = useGravity; }
	void SetIsKinematic(bool isKinematic) { m_isKinematic = isKinematic; }
	bool IsKinematic() const { return m_isKinematic; }

	// 바닥에 서 있나. CollisionManager::Resolve 
	void SetGrounded(bool grounded) { m_grounded = grounded; }
	bool IsGrounded() const { return m_grounded; }
private:
	Vec2  m_force;                          // 이번 틱에 모인 힘
	Vec2  m_velocity;                       // 속도 
	Vec2  m_maxVelocity = { 1000.f, 1000.f };

	// 중력 가속도 (100픽셀이 1m 가정)
	Vec2  m_gravity = { 0.f, 980.f };
	float m_mass = 1.f;
	float m_friction = 2.5f;                // 바닥 마찰 
	float m_airDrag = 0.1f;                 // 공중 감속 
	float m_bounce = 0.f;
	bool  m_useGravity = false;
	bool  m_isKinematic = false;
	bool  m_grounded = false;
};