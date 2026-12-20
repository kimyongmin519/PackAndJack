#pragma once
#include "Enums.h"
#include "Object.h"
#include "SoundSettingsPanel.h"
#include <memory>

class Scene;
class Button;
class Texture;
class SubWindowManager
{
	DECLARE_SINGLE(SubWindowManager);

public:
	bool Init(HINSTANCE inst, HWND mainWnd, const wchar_t* className);
	void Release();

	void SetScene(Scene* scene);
	void SetVisible(SubWindowType type, bool visible);

	void Render();
	bool UpdateSettings(float dt);
	void CloseSettingsPanel();
	void RenderSettingsOverlay(HDC hdc, const RECT& area) const;
public:
	HWND GetWindow(SubWindowType type) const
	{
		const int index = static_cast<int>(type);
		if (index < 0 || index >= WINDOW_COUNT)
			return nullptr;

		return m_windows[index];
	}
private:
	HWND CreateSubWindow(const wchar_t* title,
		int x, int y, int width, int height);

	void RenderWindow(SubWindowType type);
	void ToggleSettingsPanel();
	void RenderSettingsButton(HDC hdc) const;
private:
	static constexpr int WINDOW_COUNT =
		static_cast<int>(SubWindowType::END);

	HWND m_windows[WINDOW_COUNT] = { };

	HINSTANCE m_instance = nullptr;
	HWND m_mainWindow = nullptr;

	Scene* m_curScene = nullptr;

	const wchar_t* m_className = nullptr;

	std::unique_ptr<Object> m_settingsButtonOwner;
	Button* m_settingsButton = nullptr;
	const Texture* m_settingsButtonTex = nullptr;
	bool m_settingsOpen = false;
	float m_recElapsed = 0.f;

	//설정 패널 관련
	void ChangeVolumeLevel(bool isBgm, int delta);

	static constexpr int MAX_VOLUME_LEVEL = 10;
	int m_bgmVolumeLevel = MAX_VOLUME_LEVEL;
	int m_sfxVolumeLevel = MAX_VOLUME_LEVEL;
	std::unique_ptr<SoundSettingsPanel> m_soundSettingsPanel;
};

