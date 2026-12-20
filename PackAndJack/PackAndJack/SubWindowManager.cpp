#include "pch.h"
#include "SubWindowManager.h"
#include "Scene.h"
#include "Button.h"
#include "ResourceManager.h"
#include "SoundManager.h"
#include <dwmapi.h>
#pragma comment(lib, "dwmapi.lib")

bool SubWindowManager::Init(HINSTANCE instance, HWND mainWnd, const wchar_t* className)
{
	Release();

	if (instance == nullptr || className == nullptr)
		return false;

	m_instance = instance;
	m_mainWindow = mainWnd;
	m_className = className;

	RECT mainRt = { };

	if (!::GetWindowRect(m_mainWindow, &mainRt))
	{
		Release();
		return false;
	}

	const int leftX = mainRt.left - LEFT_SUBWINDOW_WIDTH - SIDE_SUBWINDOW_GAP;

	m_windows[static_cast<int>(SubWindowType::Pov)] =
		CreateSubWindow(L"Pov",
			leftX,mainRt.
			top,LEFT_SUBWINDOW_WIDTH,LEFT_SUBWINDOW_HEIGHT);

	m_windows[static_cast<int>(SubWindowType::Item)] =
		CreateSubWindow(L"Item",
			leftX,mainRt.
			top + LEFT_SUBWINDOW_HEIGHT + SIDE_SUBWINDOW_GAP,
			LEFT_SUBWINDOW_WIDTH,LEFT_SUBWINDOW_HEIGHT);

	m_windows[static_cast<int>(SubWindowType::Settings)] =
		CreateSubWindow(L"Settings",
			mainRt.right + SIDE_SUBWINDOW_GAP,
			mainRt.top,RIGHT_SUBWINDOW_WIDTH,RIGHT_SUBWINDOW_HEIGHT);

	m_windows[static_cast<int>(SubWindowType::Collection)] =
		CreateSubWindow(L"Collection",
			mainRt.right + SIDE_SUBWINDOW_GAP,mainRt.top + RIGHT_SUBWINDOW_HEIGHT + SIDE_SUBWINDOW_GAP,
			RIGHT_SUBWINDOW_WIDTH, RIGHT_SUBWINDOW_HEIGHT);

	const int mainHeight = mainRt.bottom - mainRt.top;
	const int leftArrowY = mainRt.top + (mainHeight - LEFT_SUBWINDOW_HEIGHT) / 2.f;
	const int rightArrowY = mainRt.top + (mainHeight - RIGHT_SUBWINDOW_HEIGHT) / 2.f;

	m_windows[static_cast<int>(SubWindowType::LeftArrow)] =
		CreateSubWindow(L"LeftArrow",
			leftX, leftArrowY,
			LEFT_SUBWINDOW_WIDTH, LEFT_SUBWINDOW_HEIGHT);

	m_windows[static_cast<int>(SubWindowType::RightArrow)] =
		CreateSubWindow(L"RightArrow",
			mainRt.right + SIDE_SUBWINDOW_GAP, rightArrowY,
			RIGHT_SUBWINDOW_WIDTH, RIGHT_SUBWINDOW_HEIGHT);

	m_windows[static_cast<int>(SubWindowType::SettingsPanel)] =
		CreateSubWindow(L"SettingsPanel",
			mainRt.left, mainRt.top, WINDOW_WIDTH / 2, WINDOW_HEIGHT / 2);

	m_windows[static_cast<int>(SubWindowType::Gage)] =
		CreateSubWindow(L"Gage",
			mainRt.left, mainRt.top - 60.f, WINDOW_WIDTH, 50.f);

	m_windows[static_cast<int>(SubWindowType::CctvBattery)] =
		CreateSubWindow(L"CctvBattery", mainRt.left, mainRt.top,
			CCTV_WIDTH, CCTV_BATTERY_HEIGHT);

	for (HWND window : m_windows)
	{
		if (window == nullptr)
		{
			Release();
			return false;
		}
	}

	m_settingsButtonTex = GET_SINGLE(ResourceManager)->GetTexture(L"Settings");
	m_settingsButtonOwner = std::make_unique<Object>();
	m_settingsButtonOwner->SetPos({
		RIGHT_SUBWINDOW_WIDTH * 0.5f, RIGHT_SUBWINDOW_HEIGHT * 0.5f
	});
	m_settingsButtonOwner->SetSize({ 125.f, 125.f });
	m_settingsButton = m_settingsButtonOwner->AddComponent<Button>();
	m_settingsButton->SetInputWindow(GetWindow(SubWindowType::Settings));
	m_settingsButton->SetClickCallback([this]() { ToggleSettingsPanel(); });
	m_soundSettingsPanel = std::make_unique<SoundSettingsPanel>();
	m_soundSettingsPanel->Init(GetWindow(SubWindowType::SettingsPanel));

	return true;
}

bool SubWindowManager::UpdateSettings(float dt)
{
	const bool wasOpen = m_settingsOpen;
	if (m_settingsButton != nullptr)
		m_settingsButton->Update();

	if (m_settingsOpen)
	{
		m_recElapsed = std::fmod(m_recElapsed + dt, 1.f);
		m_soundSettingsPanel->Update();
	}

	if (m_settingsOpen && GET_KEYDOWN(Key::ESC))
		CloseSettingsPanel();

	if (m_settingsOpen)
		m_recElapsed = std::fmod(m_recElapsed + dt, 1.f);

	// Consume the settings press before scenes that react to any mouse click.
	const bool settingsPressed = m_settingsButton != nullptr &&
		m_settingsButton->GetState() == ButtonState::Pressed;
	return wasOpen || m_settingsOpen || settingsPressed;
}

void SubWindowManager::ToggleSettingsPanel()
{
	if (m_settingsOpen)
	{
		CloseSettingsPanel();
		return;
	}

	const HWND window = GetWindow(SubWindowType::SettingsPanel);
	RECT area = {};
	POINT origin = {};
	if (!::GetClientRect(m_mainWindow, &area) || !::ClientToScreen(m_mainWindow, &origin))
		return;

	const int width = area.right - area.left;
	const int height = area.bottom - area.top;
	const int panelWidth = width / 2;
	const int panelHeight = height / 2;
	if (panelWidth <= 0 || panelHeight <= 0)
		return;

	if (!::SetWindowPos(window, HWND_TOP,
		origin.x + (width - panelWidth) / 2,
		origin.y + (height - panelHeight) / 2,
		panelWidth, panelHeight, SWP_NOACTIVATE | SWP_SHOWWINDOW))
		return;

	m_soundSettingsPanel->Layout(panelWidth, panelHeight);
	m_settingsOpen = true;
	m_recElapsed = 0.f;
}

void SubWindowManager::CloseSettingsPanel()
{
	if (m_settingsOpen)
		SetVisible(SubWindowType::SettingsPanel, false);

	m_settingsOpen = false;
	m_recElapsed = 0.f;
}

void SubWindowManager::RenderSettingsOverlay(HDC hdc, const RECT& area) const
{
	if (!m_settingsOpen)
		return;

	const Vec2 size = { area.right - area.left, area.bottom - area.top };
	const Vec2 center = { area.left + size.x / 2.f, area.top + size.y / 2.f };
	Utils::DrawAlpha(hdc, center, size, RGB(255, 255, 255), 112);

	if (m_recElapsed < 0.5f)
	{
		GDISelector font(hdc, FontType::Default);
		Utils::DrawTextColorBox(hdc, { area.left + 56.f, area.top + 32.f },
			{ 80.f, 40.f }, L"REC", RGB(230, 25, 25));
	}
}

void SubWindowManager::RenderSettingsButton(HDC hdc) const
{
	if (m_settingsButton == nullptr)
		return;

	const Vec2 pos = m_settingsButtonOwner->GetPos();
	const Vec2 size = m_settingsButtonOwner->GetSize() * m_settingsButton->GetVisualScale();
	if (m_settingsButtonTex != nullptr)
	{
		Utils::DrawTexture(hdc, m_settingsButtonTex, pos, size);
		return;
	}

	Utils::DrawAlpha(hdc, pos, size, RGB(68, 76, 94), 255);

	GDISelector font(hdc, FontType::DefaultSmall);
	Utils::DrawTextColorBox(hdc, pos, size, L"\uC124\uC815", RGB(255, 255, 255));
}

void SubWindowManager::Render()
{
	if (m_curScene == nullptr)
		return;

	for (int i = 0; i < WINDOW_COUNT; ++i)
	{
		RenderWindow(static_cast<SubWindowType>(i));
	}
}

void SubWindowManager::RenderWindow(SubWindowType type)
{
	const int index = static_cast<int>(type);

	if (index < 0 || index >= WINDOW_COUNT)
		return;

	HWND wnd = m_windows[index];
	if (!::IsWindowVisible(wnd))
		return;

	RECT area = {};
	if (!GetClientRect(wnd, &area))
		return;

	HDC hdc = ::GetDC(wnd);

	if (hdc == nullptr)
		return;

	HBRUSH backgroundBrush = GET_SINGLE(ResourceManager)->GetBrush(BrushType::BGBrush);
	
	::FillRect(hdc, &area, backgroundBrush);

	if (type == SubWindowType::Settings)
		RenderSettingsButton(hdc);
	else if (type == SubWindowType::SettingsPanel)
		m_soundSettingsPanel->Render(hdc);
	else
		m_curScene->RenderSubWindow(type, hdc, area);

	::ReleaseDC(wnd, hdc);
}

HWND SubWindowManager::CreateSubWindow(const wchar_t* title, int x, int y, int width, int height)
{
	HWND wnd = ::CreateWindowExW(0, m_className, title,
		WS_POPUP, x, y, width, height, m_mainWindow, nullptr, m_instance, nullptr);

	if (wnd == nullptr)
		return nullptr;

	DWM_WINDOW_CORNER_PREFERENCE corner = DWMWCP_ROUND;

	::DwmSetWindowAttribute(wnd, DWMWA_WINDOW_CORNER_PREFERENCE,
		&corner, sizeof(corner));

	return wnd;
}

void SubWindowManager::SetVisible(SubWindowType type,bool visible)
{
	const int index = static_cast<int>(type);

	if (index < 0 || index >= WINDOW_COUNT)
		return;

	HWND window = m_windows[index];

	::ShowWindow(window, visible ? SW_SHOWNOACTIVATE : SW_HIDE);
}

void SubWindowManager::SetScene(Scene* scene)
{
	CloseSettingsPanel();
	m_curScene = scene;

	// ¾ÀÀÌ ¹Ù²î¸é ¿ÞÂÊ µÎ Ã¢Àº ¿ì¼± ¼û±è.
	SetVisible(SubWindowType::Pov, false);
	SetVisible(SubWindowType::Item, false);
	SetVisible(SubWindowType::Collection, false);
	SetVisible(SubWindowType::LeftArrow, false);
	SetVisible(SubWindowType::RightArrow, false);
	SetVisible(SubWindowType::Gage, false);

	// ¼³Á¤Ã¢Àº È°¼º ¾ÀÀÌ ÀÖÀ¸¸é Ç¥½Ã.
	SetVisible(SubWindowType::Settings, scene != nullptr);
}

void SubWindowManager::Release()
{
	CloseSettingsPanel();
	m_soundSettingsPanel.reset();
	m_settingsButton = nullptr;
	m_settingsButtonTex = nullptr;
	m_settingsButtonOwner.reset();
	m_curScene = nullptr;

	for (HWND& wnd : m_windows)
	{
		if (::IsWindow(wnd))
			::DestroyWindow(wnd);

		wnd = nullptr;
	}

	m_instance = nullptr;
	m_mainWindow = nullptr;
	m_className = nullptr;
}

void SubWindowManager::ChangeVolumeLevel(bool isBgm, int delta)
{
	int& level = isBgm ? m_bgmVolumeLevel : m_sfxVolumeLevel;
	level = std::clamp(level + delta, 0, MAX_VOLUME_LEVEL);

	const float volume = static_cast<float>(level) / MAX_VOLUME_LEVEL;
	if (isBgm)
		GET_SINGLE(SoundManager)->SetBGMVolume(volume);
	else
		GET_SINGLE(SoundManager)->SetSFXVolume(volume);
}
