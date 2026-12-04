#pragma once
#include "Component.h"
enum class ColliderType
{
	Box, Circle
};

class Collider : public Component
{
protected:
	Collider(ColliderType type); // 타입받아서 생성
	~Collider();
public:
	void Render(HDC hdc) override;
public:
	ColliderType GetType() const { return m_type; }
	// owner 중심에서 얼마나 떨어졌나
	void SetOffset(Vec2 offset) { m_offset = offset; }
	// owner 위치 + offset
	Vec2 GetCenter() const;
	// owner 각도
	float GetAngle() const;
	UINT GetId() const { return m_id; }
	void AddTouch(int delta) { m_touchCount += delta; }
	static void ToggleShow() { m_show = !m_show; }
	void SetTrigger(bool trigger) { m_trigger = trigger; }
	bool IsTrigger() const { return m_trigger; }
private:
	bool m_trigger = false;
	int m_touchCount = 0;
	UINT m_id;
	inline static bool m_show = false;
	inline static UINT m_nextId = 0;
	ColliderType m_type;
	Vec2 m_offset;
};
