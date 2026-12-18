#pragma once
#include "Object.h"
#include "Enums.h"

template<typename T>
concept ObjectType = std::is_convertible_v<T*, Object*>;
struct PendingObject
{
	std::unique_ptr<Object> obj;
	Layer layer;
};
class Scene
{
public:
	Scene() = default;
	virtual  ~Scene();
	Scene(const Scene&) = delete;
	Scene& operator =(const Scene&) = delete;
public:
	virtual void Init() = 0; // abstract
	void Update();
	void Render(HDC hdc);
	void RenderSubWindow(SubWindowType type,HDC hdc,const RECT& area);
	void Release();
	void RemoveDeadObjects();
	void FixedUpdate(float dt);
protected:
	virtual void OnUpdate() {}
	virtual void OnRenderBackground(HDC hdc) {}
	virtual void OnRender(HDC hdc) {}
	virtual void OnRenderSubWindow(SubWindowType type,HDC hdc,const RECT& area){}
	virtual void OnRelease() {}
	const std::vector<std::unique_ptr<Object>>& GetObjects(Layer layer) const
	{
		return m_objects[static_cast<UINT>(layer)];
	}
public:
	template<ObjectType T>
	T* AddObject(Layer layer)
	{
		//T* obj = new T;
		auto obj = std::make_unique<T>();
		T* rawPtr = obj.get();
		rawPtr->SetLayer(layer);
		//m_objects[(UINT)layer].push_back(std::move(obj));
		m_pendingObjs.push_back({ std::move(obj), layer });
		return rawPtr;
	}
	void Flush();
private:
	//vector<Object*> m_objects[(UINT)(Layer::END)];
	vector<std::unique_ptr<Object>> m_objects[(UINT)(Layer::END)];
	vector<PendingObject> m_pendingObjs;
};

