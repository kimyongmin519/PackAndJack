#include "pch.h"
#include "Core.h"
#include "SceneManager.h"
#include "ResourceManager.h"
#include "CollisionManager.h"
#include "SoundManager.h"
void Core::MainUpdate()
{
	Time::Update();
	Input::Update();
	// 게임 로직
	GET_SINGLE(SceneManager)->Update();
	// 물리: 쌓인 시간만큼 1/60초씩(흔한 물리들이 기본값 60)
	m_physicsAccum += fDT;
	while (m_physicsAccum >= FIXED_DT)
	{
		// 힘 -> 속도 -> 위치 (이걸 적분한다고 한다)
		GET_SINGLE(SceneManager)->FixedUpdate(FIXED_DT);
		// 겹침 -> 밀어내기(Resolve) -> Enter/Stay/Exit
		GET_SINGLE(CollisionManager)->Update();
		m_physicsAccum -= FIXED_DT;
	}
	// 지연이벤트 처리
	GET_SINGLE(SceneManager)->Flush();
	// 위에서 요청한 Sound요청 밑에서 받아주기
	GET_SINGLE(SoundManager)->Update();
}
bool Core::Init(HWND hWnd, HWND leftWnd, HWND rightWnd)
{
	//코어에서 매니저들이랑 주축이 되는 애들을 Init시켜준다.
	m_hWnd = hWnd;
	m_hDC = ::GetDC(m_hWnd);
	::SetStretchBltMode(m_hDC, COLORONCOLOR);
	m_hLeftWnd = leftWnd;
	m_hRightWnd = rightWnd;

	Time::Init();
	GET_SINGLE(ResourceManager)->Init();
	GET_SINGLE(SceneManager)->Init();
	CreateBackBuffer();
	return true;
}
void Core::CleanUp()
{
	//m_gameScene.Release();
	GET_SINGLE(SceneManager)->Release();
	GET_SINGLE(ResourceManager)->Release();
	ReleaseBackBuffer();
	::ReleaseDC(m_hWnd, m_hDC);
}


void Core::ReleaseBackBuffer()
{
	::DeleteDC(m_hAlphaDC);
	::DeleteObject(m_hAlphaBit);

	::DeleteDC(m_hTempDC);
	::DeleteObject(m_hTempBit);

	::DeleteDC(m_hBackDC);
	::DeleteObject(m_hBackBit);

	::SelectObject(m_hBackgroundDC, m_hOldBackgroundBitmap);
	::DeleteObject(m_hBackgroundBitmap);
	::DeleteDC(m_hBackgroundDC);

	m_hBackgroundBitmap = nullptr;
	m_hOldBackgroundBitmap = nullptr;
	m_hBackgroundDC = nullptr;
}
void Core::CreateBackBuffer()
{
	m_hBackBit = ::CreateCompatibleBitmap(m_hDC, WINDOW_WIDTH, WINDOW_HEIGHT);
	m_hBackDC = ::CreateCompatibleDC(m_hDC);
	::SelectObject(m_hBackDC, m_hBackBit);

	m_hTempBit = ::CreateCompatibleBitmap(m_hDC, WINDOW_WIDTH, WINDOW_HEIGHT);
	m_hTempDC = ::CreateCompatibleDC(m_hDC);
	m_hOldTempBit = (HBITMAP)::SelectObject(m_hTempDC, m_hTempBit);

	m_hAlphaBit = ::CreateCompatibleBitmap(m_hDC, 1, 1);
	m_hAlphaDC = ::CreateCompatibleDC(m_hDC);
	m_hOldAlphaBit = (HBITMAP)::SelectObject(m_hAlphaDC, m_hAlphaBit);

	int screenWidth = ::GetSystemMetrics(SM_CXSCREEN);
	int screenHeight = ::GetSystemMetrics(SM_CYSCREEN);

	m_hBackgroundDC = ::CreateCompatibleDC(m_hDC);
	m_hBackgroundBitmap = ::CreateCompatibleBitmap(
		m_hDC, screenWidth, screenHeight);
	m_hOldBackgroundBitmap = (HBITMAP)::SelectObject(
		m_hBackgroundDC, m_hBackgroundBitmap);

	// 배경 백 버퍼에 한번 색칠해주깅
	{
		GDISelector bgSelector(m_hBackgroundDC, BrushType::BGBrush);

		::PatBlt(
			m_hBackgroundDC, 0, 0,
			screenWidth, screenHeight,
			PATCOPY);
	}

	//// 멀티 윈도우 버전
	//m_hBackBit = ::CreateCompatibleBitmap(m_hDC, WINDOW_WIDTH + MAIN_OFFSET, WINDOW_HEIGHT);
	//m_hBackDC = ::CreateCompatibleDC(m_hDC);
	//::SelectObject(m_hBackDC, m_hBackBit);
	//::SetViewportOrgEx(m_hBackDC, MAIN_OFFSET, 0, nullptr);
}

void Core::MainRender()
{
	{
		GDISelector bgSelector(m_hBackDC, BrushType::BGBrush);

		::PatBlt(m_hBackDC, 0, 0, WINDOW_WIDTH, WINDOW_HEIGHT, PATCOPY);
	} //GDI셀럭터가 소멸자로 GDI 딜리트를 관리하기 때문에 코드블럭으로 감싸줘야한다.

	//메인 백버퍼에 백그라운드 버퍼에 있는 내용을 옮겨서 서브창들도 백그라운드가 적용되게.
	::BitBlt(m_hBackDC, 0, 0,WINDOW_WIDTH, WINDOW_HEIGHT,m_hBackgroundDC, 0, 0,SRCCOPY);

	GET_SINGLE(SceneManager)->Render(m_hBackDC);

	::StretchBlt(m_hDC, 0, 0,WINDOW_WIDTH * SCALE, WINDOW_HEIGHT * SCALE,
		m_hBackDC, 0, 0,WINDOW_WIDTH, WINDOW_HEIGHT,SRCCOPY);

	DrawSubWindow(m_hLeftWnd);
	DrawSubWindow(m_hRightWnd);

}


void Core::DrawSubWindow(HWND hWnd)
{
	if (hWnd == nullptr || m_hBackgroundDC == nullptr)
		return;

	RECT area = {};
	if (!::GetClientRect(hWnd, &area))
		return;

	int width = area.right - area.left;
	int height = area.bottom - area.top;
	if (width <= 0 || height <= 0)
		return;

	HDC hdc = ::GetDC(hWnd);
	if (hdc == nullptr)
		return;

	::BitBlt(hdc, 0, 0, width, height,
		m_hBackgroundDC, 0, 0, SRCCOPY);

	::ReleaseDC(hWnd, hdc);
}

void Core::GameLoop()
{
	MainUpdate();
	//
	MainRender();
}



