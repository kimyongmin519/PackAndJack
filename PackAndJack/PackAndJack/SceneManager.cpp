#include "pch.h"
#include "SceneManager.h"
#include "CollisionManager.h"
#include "TitleScene.h"
#include "TitleIntroScene.h"
#include "GameScene.h"
#include "SubWindowManager.h"
#include "StageScene.h"

void SceneManager::Init()
{
	RegisterScene<TitleScene>(L"Title");
	RegisterScene<TitleIntroScene>(L"TitleIntro");
	RegisterScene<StageScene>(L"StageScene");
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

//씬 전환 트랜지션 관련
void SceneManager::TransitionTo(const wstring& sceneName)
{
	if (m_transition.IsActive() ||
		m_nextScene != nullptr || m_curScene == nullptr)
		return;

	auto iter = m_scenes.find(sceneName);
	if (iter == m_scenes.end())
		return;

	Scene* targetScene = iter->second.get();
	if (targetScene == m_curScene)
		return;

	m_transitionScene = targetScene;
	m_coveredPresented = false;

	m_transition.BeginClose({
		static_cast<float>(WINDOW_WIDTH), static_cast<float>(WINDOW_HEIGHT)
		});
}
void SceneManager::NotifyFramePresented()
{
	if (m_transition.IsCovered())
		m_coveredPresented = true;
}


void SceneManager::Release()
{
	GET_SINGLE(CollisionManager)->Clear();
	GET_SINGLE(SubWindowManager)->SetScene(nullptr);
	if (m_curScene != nullptr)
		m_curScene->Release();
	m_scenes.clear();
	m_curScene = nullptr;
}

void SceneManager::Update()
{
	m_transition.Update(Time::GetUnscaledDT());

	if (m_curScene != nullptr)
		m_curScene->Update();
}

void SceneManager::Render(HDC hdc)
{
	if (m_curScene != nullptr)
		m_curScene->Render(hdc);

	RECT area = {0,0,
		static_cast<LONG>(WINDOW_WIDTH),
		static_cast<LONG>(WINDOW_HEIGHT)
	};

	m_transition.Render(hdc, area);
}


void SceneManager::RenderPovWindow(HDC hdc, const RECT& area)
{
	if (m_curScene != nullptr)
	{
		m_curScene->RenderSubWindow(
			SubWindowType::Pov, hdc, area);
	}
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

	bool openAfterChange = false;

	// 완전히 닫힌 화면을 출력한 후에 교체, TransitionTo로 씬 로드를 했을 때만 실행되도록
	if (m_transitionScene != nullptr &&m_transition.IsCovered() &&
		m_coveredPresented)
	{
		m_nextScene = m_transitionScene;
		m_transitionScene = nullptr;

		m_coveredPresented = false;
		openAfterChange = true;
	}

	if (m_nextScene == nullptr)
		return;

	GET_SINGLE(CollisionManager)->Clear();

	if (m_curScene != nullptr)
		m_curScene->Release();

	m_curScene = m_nextScene;
	m_nextScene = nullptr;

	Time::Reset();

	GET_SINGLE(SubWindowManager)->SetScene(m_curScene);
	m_curScene->Init();
	m_curScene->Flush();

	// 새 씬의 준비가 끝났으면 여는 모션
	if (openAfterChange)
		m_transition.BeginOpen();
}

void SceneManager::FixedUpdate(float dt)
{
	if (m_curScene != nullptr)
		m_curScene->FixedUpdate(dt);
}