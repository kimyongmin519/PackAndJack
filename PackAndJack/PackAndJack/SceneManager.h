#pragma once
#include "Scene.h"
#include "IrisTransition.h"
template<typename T>
concept SceneType = std::is_convertible_v<T*, Scene*>;

struct StageResult
{
	int collectedMoney = 0;
	int totalMoney = 0;
	float elapsedSeconds = 0.f;
	float timeStarLimitSeconds = 60.f;
};

class SceneManager
{
	DECLARE_SINGLE(SceneManager);
public:
	// todo: changescene;
	void Init();
	void Update(); // ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½ï¿?update();
	void Render(HDC hdc);
	void RenderPovWindow(HDC hdc, const RECT& area);
	void Release();
	void RemoveDeadObjects();
	void Flush();
	void FixedUpdate(float dt);
public:
	void LoadScene(const wstring& sceneName);
	Scene* GetCurScene() const { return m_curScene; }
	void TransitionTo(const wstring& sceneName);
	void NotifyFramePresented();
public:
	void SetStageResult(const StageResult& result)
	{
		m_stageResult = result;
	}

	StageResult GetStageResult() const
	{
		return m_stageResult;
	}
	void SetRetryScene(const wstring& sceneName)
	{
		m_retrySceneName = sceneName;
	}

	const wstring& GetRetryScene() const
	{
		return m_retrySceneName;
	}

	int GetBestStageStars(const wstring& sceneName) const;
	void RecordStageBestStars(const wstring& sceneName, int stars);

private:
	void LoadStageRecords();
	void SaveStageRecords() const;
	template<SceneType T>
	void RegisterScene(const wstring& sceneName)
	{
		if (m_scenes.contains(sceneName))
			return;
		//m_scenes[sceneName] = new T;
		m_scenes[sceneName] = std::make_unique<T>();
	}
private:
	Scene* m_curScene = nullptr;
	Scene* m_nextScene = nullptr;
	std::unordered_map<wstring, std::unique_ptr<Scene>> m_scenes;
	IrisTransition m_transition;

	Scene* m_transitionScene = nullptr;
	bool m_coveredPresented = false;

	StageResult m_stageResult = {};
	wstring m_retrySceneName;
	std::unordered_map<wstring, int> m_stageBestStars;
	wstring m_stageRecordsPath;
};

