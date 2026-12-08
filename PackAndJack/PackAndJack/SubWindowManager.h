#pragma once
#include "Enums.h"

class Scene;
class SubWindowManager
{
	DECLARE_SINGLE(SubWindowManager);

public:
	bool Init(HINSTANCE inst, HWND mainWnd, const wchar_t* className);
	void Release();

	void SetScene(Scene* scene);
	void SetVisible(SubWindowType type, bool visible);

	void UpdatePosition();
	void Render();

private:
	HWND CreateSubWindow(const wchar_t* title,
		int x, int y, int width, int height);

	void RenderWindow(SubWindowType type);
private:
	static constexpr int WINDOW_COUNT =
		static_cast<int>(SubWindowType::END);

	HWND m_windows[WINDOW_COUNT] = { };

	HINSTANCE m_instance = nullptr;
	HWND m_mainWindow = nullptr;

	Scene* m_curScene = nullptr;

	const wchar_t* m_className = nullptr;
};

