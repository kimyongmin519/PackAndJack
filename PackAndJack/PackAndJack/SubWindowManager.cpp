#include "pch.h"
#include "SubWindowManager.h"
#include "Scene.h"
#include "ResourceManager.h"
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

	for (HWND window : m_windows)
	{
		if (window == nullptr)
		{
			Release();
			return false;
		}
	}

	return true;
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

	RECT area = {};
	if (!GetClientRect(wnd, &area))
		return;

	HDC hdc = ::GetDC(wnd);

	if (hdc == nullptr)
		return;

	HBRUSH backgroundBrush = GET_SINGLE(ResourceManager)->GetBrush(BrushType::BGBrush);
	
	::FillRect(hdc, &area, backgroundBrush);
	if (m_curScene != nullptr)
	{
		m_curScene->RenderSubWindow(type, hdc, area);
	}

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
	m_curScene = scene;

	// ¾ÀÀÌ ¹Ù²î¸é ¿ÞÂÊ µÎ Ã¢Àº ¿ì¼± ¼û±è.
	SetVisible(SubWindowType::Pov, false);
	SetVisible(SubWindowType::Item, false);
	SetVisible(SubWindowType::Collection, false);

	// ¼³Á¤Ã¢Àº È°¼º ¾ÀÀÌ ÀÖÀ¸¸é Ç¥½Ã.
	SetVisible(SubWindowType::Settings, scene != nullptr);
}

void SubWindowManager::Release()
{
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
