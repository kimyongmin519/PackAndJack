#include "pch.h"
#include "Scene.h"
//#include "Object.h"
#include "SceneManager.h"
Scene::~Scene()
{
	Release();
}
void Scene::Update()
{
	for (auto& layer : m_objects)
	{
		//for (Object* obj : layer)
		//	obj->Update();
		for (size_t i = 0; i < layer.size(); ++i)
		{
			Object* obj = layer[i].get();
			if (!obj->IsActive() || obj->IsDead())
				continue;
			obj->Update();
			obj->ComponentUpdate();
		}
	}
	OnUpdate();
}

void Scene::Render(HDC hdc)
{
	OnRenderBackground(hdc);

	auto byZ = [](const std::unique_ptr<Object>& first,
		const std::unique_ptr<Object>& second)
		{
			return first->GetZOrder() < second->GetZOrder();
		};
	for (auto& layer : m_objects)
	{
		//for (Object* obj : layer)
		//std::sort(); // introSort.
		if (!std::is_sorted(layer.begin(), layer.end(), byZ))
			std::stable_sort(layer.begin(), layer.end(), byZ);
		for (auto& obj : layer)
		{
			if (!obj->IsActive())
				continue;
			// todo: 선택
			obj->Render(hdc);			// 자기
			obj->ComponentRender(hdc); // 부품
		}
	}
	//추가 렌더
	OnRender(hdc);

	//객체 UI
	for (auto& layer : m_objects)
	{
		for (auto& obj : layer)
		{
			if (!obj->IsActive() || obj->IsDead())
				continue;

			obj->RenderUI(hdc);
		}
	}
}

void Scene::RenderSubWindow(SubWindowType type, HDC hdc, const RECT& area)
{
	OnRenderSubWindow(type, hdc, area);
}


void Scene::RemoveDeadObjects()
{
	vector<std::unique_ptr<Object>> dead;
	for (auto& layer : m_objects)
	{
		for (auto& obj : layer)
		{
			if (obj->IsDead())
				dead.push_back(std::move(obj));
		}
		std::erase(layer, nullptr);
	}
	dead.clear();
}
void Scene::FixedUpdate(float dt)
{
	for (auto& layer : m_objects)
	{
		for (auto& obj : layer)
		{
			if (!obj->IsActive() || obj->IsDead())
				continue;
			obj->FixedUpdate(dt);              // 물리 넣기
			obj->ComponentFixedUpdate(dt);     // 물리 기반으로 거속시 반영
		}
	}
}
void Scene::Flush()
{
	// 지연삭제 
	RemoveDeadObjects();

	// 지연추가
	for (auto& pending : m_pendingObjs)
	{
		m_objects[(UINT)pending.layer].push_back(std::move(pending.obj));
	}
	m_pendingObjs.clear();
}

void Scene::Release()
{
	OnRelease();
	for (auto& layer : m_objects)
	{
		//for (Object* obj : layer)
		//{
		//	SAFE_DELETE(obj);
		//}
		layer.clear();
	}
	m_pendingObjs.clear();
}
