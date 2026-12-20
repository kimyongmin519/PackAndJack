#include "pch.h"
#include "SceneManager.h"
#include "CollisionManager.h"
#include "TitleScene.h"
#include "TitleIntroScene.h"
#include "StoreGameScene.h"
#include "SubWindowManager.h"
#include "StageScene.h"
#include "GameOverScene.h"
#include "ResultScene.h"
#include "BankGameScene.h"
#include <fstream>

void SceneManager::Init()
{
	LoadStageRecords();
	RegisterScene<TitleScene>(L"Title");
	RegisterScene<TitleIntroScene>(L"TitleIntro");
	RegisterScene<StageScene>(L"StageScene");
	RegisterScene<StoreGameScene>(L"Store");
	RegisterScene<BankGameScene>(L"Bank");
	RegisterScene<GameOverScene>(L"GameOver");
	RegisterScene<ResultScene>(L"Result");

	LoadScene(L"Title");
}

int SceneManager::GetBestStageStars(const wstring& sceneName) const
{
	auto iter = m_stageBestStars.find(sceneName);
	return iter != m_stageBestStars.end() ? iter->second : 0;
}

void SceneManager::RecordStageBestStars(const wstring& sceneName, int stars)
{
	if (sceneName.empty())
		return;

	stars = std::clamp(stars, 0, 3);
	int& bestStars = m_stageBestStars[sceneName];
	if (stars <= bestStars)
		return;

	bestStars = stars;
	SaveStageRecords();
}

void SceneManager::LoadStageRecords()
{
	m_stageBestStars.clear();

	wchar_t localAppData[MAX_PATH] = {};
	const DWORD pathLength = ::GetEnvironmentVariableW(
		L"LOCALAPPDATA", localAppData, MAX_PATH);
	if (pathLength == 0 || pathLength >= MAX_PATH)
		return;

	std::error_code error;
	const fs::path saveDirectory = fs::path(localAppData) / L"PackAndJack";
	fs::create_directories(saveDirectory, error);
	if (error)
		return;

	m_stageRecordsPath = (saveDirectory / L"StageRecords.txt").wstring();
	std::wifstream input{ fs::path(m_stageRecordsPath) };
	wstring sceneName;
	int stars = 0;
	while (input >> sceneName >> stars)
	{
		if (!sceneName.empty() && stars >= 0 && stars <= 3)
			m_stageBestStars[sceneName] = stars;
	}
}

void SceneManager::SaveStageRecords() const
{
	if (m_stageRecordsPath.empty())
		return;

	std::wofstream output{ fs::path(m_stageRecordsPath), std::ios::trunc };
	if (!output)
		return;

	for (const auto& [sceneName, stars] : m_stageBestStars)
		output << sceneName << L' ' << stars << L'\n';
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

//�� ��ȯ Ʈ������ ����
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

	// �� ���� �غ� �������� ���� ���
	if (openAfterChange)
		m_transition.BeginOpen();
}

void SceneManager::FixedUpdate(float dt)
{
	if (m_curScene != nullptr)
		m_curScene->FixedUpdate(dt);
}