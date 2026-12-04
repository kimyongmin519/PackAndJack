#pragma once
class Object;

// 오브젝트에 붙이는 컴포넌트
class Component
{
public:
	Component() = default;
	virtual ~Component() = default;
	// 복사 금지
	Component(const Component&) = delete;
	Component& operator=(const Component&) = delete;
public:
	virtual void Update() {}
	virtual void Render(HDC hdc) {}
	virtual void FixedUpdate(float dt) {}
public:
	Object* GetOwner() const { return m_owner; }
	void SetOwner(Object* owner) { m_owner = owner; }
private:
	Object* m_owner = nullptr;
};

