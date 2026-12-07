#pragma once
#include "Vec2.h"
#include "ViewSwitchNoise.h"

class Core
{
	DECLARE_SINGLE(Core);
public:
	bool Init(HWND hWnd, HWND leftWnd, HWND rightWnd, HWND cctvWnd);
	void GameLoop();
	void CleanUp();
private:
	void MainUpdate();
	void MainRender();
	void DrawSubWindow(HWND hWnd);
	void CreateBackBuffer();
	void ReleaseBackBuffer();
public:
	HWND GetHwnd() const { return m_hWnd; }
	HDC  GetMainDC() const { return m_hDC; }
	void SetSubHwnd(HWND hWnd)
	{
		
	}
	HDC GetTempDC() const { return m_hTempDC; }
	HDC GetAlphaDC() const { return m_hAlphaDC; }
public:
	void SetPackMode(bool enabled);
	void SetCctvCenter(Vec2 position)
	{
		m_cctvCenter = position;
	}
	bool GetisPackMode()
	{
		return m_isPackMode;
	}
	void PlayViewSwitchNoise()
	{
		m_viewSwitchNoise.Play();
	}
private:
	void DrawCctvWindow();
private:
	float		m_physicsAccum = 0.f;

	HDC			m_hAlphaDC = nullptr;
	HBITMAP     m_hAlphaBit = nullptr;
	HBITMAP		m_hOldAlphaBit = nullptr;

	HDC     m_hTempDC = nullptr;
	HBITMAP m_hTempBit = nullptr;
	HBITMAP m_hOldTempBit = nullptr;

	HDC m_hBackgroundDC = nullptr;
	HBITMAP m_hBackgroundBitmap = nullptr;
	HBITMAP m_hOldBackgroundBitmap = nullptr;
	// 비트맵
	HBITMAP m_hBackBit = nullptr;
	HBITMAP m_hOldBackBit = nullptr;
	HDC		m_hBackDC = nullptr;
	HWND	m_hWnd;
	HDC		m_hDC;

	//서브창
	HWND m_hLeftWnd = nullptr;
	HWND m_hRightWnd = nullptr;
	HWND m_hCctvWnd = nullptr;

	Vec2 m_cctvCenter = {};
	//GameScene m_gameScene;
	//Object m_obj;

	ViewSwitchNoise m_viewSwitchNoise;
private:
	bool m_isPackMode = false;
};
