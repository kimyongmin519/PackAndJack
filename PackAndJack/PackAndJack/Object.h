#pragma once
//class Component;
class Collider;
#include "Component.h"

template<typename T>
concept ComponentType = std::is_convertible_v<T*, Component*>;
class Object
{
public:
	Object();
	virtual ~Object(); // 가상 소멸자
public:
	virtual void OnCollisionEnter(Collider* other) {}
	virtual void OnCollisionStay(Collider* other) {}
	virtual void OnCollisionExit(Collider* other) {}
public:							// 가변인자
	template<ComponentType T, typename... Args>
	T* AddComponent(Args&&... args) // 전달참조
	{
		// 완벽전달
		auto obj = std::make_unique<T>(std::forward<Args>(args)...);
		T* rawPtr = obj.get();
		rawPtr->SetOwner(this);
		m_components.push_back(std::move(obj));
		return rawPtr;
	}
	//static_cast<>;
	//dynamic_cast<>; // 다운캐스팅
	// RTTI(Run Time Type Information)

	//const_cast<>;
	//reinterpret_cast<>;
	template<ComponentType T>
	T* GetComponent() const
	{
		for (auto& com : m_components)
		{
			T* foundCom = dynamic_cast<T*>(com.get());
			if (foundCom != nullptr)
				return foundCom;
		}
		return nullptr;
	}
public:
	virtual void Update() {};
	virtual void Render(HDC hdc) {}
	virtual void RenderUI(HDC hdc) {};
	virtual void FixedUpdate(float dt) {}
	void ComponentUpdate();
	void ComponentRender(HDC hdc);
	void ComponentFixedUpdate(float dt);
public:
	void Translate(Vec2 delta)
	{
		m_pos += delta;
	}
	void Scale(float factor)
	{
		m_size *= factor;
	}
public:
	Vec2 GetPos() const { return m_pos; }
	void SetPos(Vec2 pos) { m_pos = pos; }
	Vec2 GetSize() const { return m_size; }
	void SetSize(Vec2 size) { m_size = size; }
	bool IsActive() const { return m_active; }
	void SetActive(bool active) { m_active = active; }
	int GetZOrder() const { return m_zOrder; }
	void SetZOrder(int z) { m_zOrder = z; }
	void SetAngle(float deg) { m_angle = deg; }
	float GetAngle() const { return m_angle; }
	void Rotate(float deg) { m_angle += deg; }
	Layer GetLayer() const { return m_layer; }
	void SetLayer(Layer layer) { m_layer = layer; }
	bool IsDead() const { return m_dead; }
	void Destroy() { m_dead = true; }
private:
	bool m_dead = false;
	Layer m_layer;
	float m_angle = 0.f;
	vector<std::unique_ptr<Component>> m_components;
	int m_zOrder = 0;
	bool m_active;
	Vec2 m_pos;
	Vec2 m_size;
};

