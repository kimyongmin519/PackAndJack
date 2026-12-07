#pragma once
#include "Scene.h"
#include "IrisTransition.h"
template<typename T>
concept SceneType = std::is_convertible_v<T*, Scene*>;
class SceneManager
{
	DECLARE_SINGLE(SceneManager);
public:
	// todo: changescene;
	void Init();
	void Update(); // ÇöÀç¾À¾Æ update();
	void Render(HDC hdc);
	void RenderLeftWindow(HDC hdc, const RECT& area);
	void Release();
	void RemoveDeadObjects();
	void Flush();
	void FixedUpdate(float dt);
public:
	void LoadScene(const wstring& sceneName);
	Scene* GetCurScene() const { return m_curScene; }
public:
	void TransitionTo(const wstring& sceneName);
	void NotifyFramePresented();
private:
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
private:
	IrisTransition m_transition;

	Scene* m_transitionScene = nullptr;
	bool m_coveredPresented = false;
};

