#pragma once
//class Scene; // 클래스 전방선언
#include "Scene.h"
template<typename T>
concept SceneType = std::is_convertible_v<T*, Scene*>;
class SceneManager
{
	DECLARE_SINGLE(SceneManager);
public:
	// todo: changescene;
	void Init();
	void Update(); // 현재씬아 update();
	void Render(HDC hdc);
	void RenderLeftWindow(HDC hdc, const RECT& area);
	void Release();
	void RemoveDeadObjects();
	void Flush();
	void FixedUpdate(float dt);
public:
	void LoadScene(const wstring& sceneName);
	Scene* GetCurScene() const { return m_curScene; }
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
	//std::unordered_map<wstring, Scene*> m_scenes;
	std::unordered_map<wstring, std::unique_ptr<Scene>> m_scenes;
	// scene
	// 역할: Scene들을 모아서 관리
	// 씬 전환, 등록
	// unordered_map

};

