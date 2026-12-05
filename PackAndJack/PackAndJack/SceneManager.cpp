#include "pch.h"
#include "SceneManager.h"
#include "CollisionManager.h"
#include "TitleScene.h"
#include "GameScene.h"

void SceneManager::Init()
{
	RegisterScene<TitleScene>(L"Title");
	RegisterScene<GameScene>(L"MainGame");

	LoadScene(L"Title");
}

void SceneManager::LoadScene(const wstring& sceneName)
{
	auto iter = m_scenes.find(sceneName);
	if (iter == m_scenes.end())
		return;
	//	if (m_curScene != nullptr)
	//		m_curScene->Release();
	m_nextScene = iter->second.get();

	//	m_curScene->Init();
}
void SceneManager::Release()
{
	//for (auto& [name, scene] : m_scenes)
	//{
	//	SAFE_DELETE(scene);
	//}
	GET_SINGLE(CollisionManager)->Clear();
	if (m_curScene != nullptr)
		m_curScene->Release();
	m_scenes.clear();
	m_curScene = nullptr;
}

void SceneManager::Update()
{
	if (m_curScene != nullptr)
		m_curScene->Update();
	//// 예약된 씬이 있으면
	//if (m_nextScene != nullptr)
	//{
	//	GET_SINGLE(CollisionManager)->Clear();
	//	// 현재 씬 있으면
	//	if (m_curScene != nullptr)
	//		m_curScene->Release();

	//	m_curScene = m_nextScene;
	//	m_nextScene = nullptr;
	//	m_curScene->Init();
	//}
	//if (m_curScene != nullptr)
	//	m_curScene->Update();

}

void SceneManager::Render(HDC hdc)
{
	//int* ptr = new int;
	if (m_curScene != nullptr)
		m_curScene->Render(hdc);
}


void SceneManager::RenderLeftWindow(HDC hdc, const RECT& area)
{
	if (m_curScene != nullptr)
		m_curScene->RenderLeftWindow(hdc, area);
}

void SceneManager::RemoveDeadObjects()
{
	if (m_curScene != nullptr)
		m_curScene->RemoveDeadObjects();
}

void SceneManager::Flush()
{
	if (m_curScene != nullptr)
		m_curScene->Flush();
	if (m_nextScene == nullptr)
		return;

	GET_SINGLE(CollisionManager)->Clear();
	if (m_curScene != nullptr)
		m_curScene->Release();

	m_curScene = m_nextScene;
	m_nextScene = nullptr;
	Time::Reset();


	m_curScene->Init();
	m_curScene->Flush();
}

void SceneManager::FixedUpdate(float dt)
{
	if (m_curScene != nullptr)
		m_curScene->FixedUpdate(dt);
}