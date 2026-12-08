#pragma once


class Window
{
public:
	Window();
	~Window();
public:
	int Run(HINSTANCE hInstance, int nCmdShow);
private:
	ATOM MyRegisterClass();
	void Create();
	void Show(int nCmdShow);
	int MessageLoop();
	static LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam);
	void UpdateSideWindowPositions();
public:
	static int ConsumeWheel()
	{
		int delta = m_wheelDelta;
		m_wheelDelta = 0;
		return delta;
	}
private:
	HINSTANCE m_hInst;
	HWND	  m_hWnd;
	inline static const wchar_t* CLASS_NAME = L"FrameWork";
	inline static int m_wheelDelta = 0;

	//¼­ºê Ã¢
	HWND m_hFovWnd = nullptr;
	HWND m_hItemWnd = nullptr;
	HWND m_hRightWnd = nullptr;
	HWND m_hCctvWnd = nullptr;
};