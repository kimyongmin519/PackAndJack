#include "pch.h"
#include "Core.h"
#include "SceneManager.h"
#include "ResourceManager.h"
#include "CollisionManager.h"
#include "SoundManager.h"
#include "SubWindowManager.h"

void Core::MainUpdate()
{
	Time::Update();
	Input::Update();

	if (GET_SINGLE(SubWindowManager)->UpdateSettings(Time::GetUnscaledDT()))
		return;

	m_viewSwitchNoise.Update(Time::GetUnscaledDT());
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
bool Core::Init(HWND hWnd, HWND cctvWnd)
{
	//코어에서 매니저들이랑 주축이 되는 애들을 Init시켜준다.
	m_hWnd = hWnd;
	m_hDC = ::GetDC(m_hWnd);
	::SetStretchBltMode(m_hDC, COLORONCOLOR);
	m_hCctvWnd = cctvWnd;

	Time::Init();
	GET_SINGLE(ResourceManager)->Init();
	GET_SINGLE(SceneManager)->Init();
	CreateBackBuffer();

	if (!m_viewSwitchNoise.Init(m_hDC))
	{
		CleanUp();
		return false;
	}

	return true;
}
void Core::CleanUp()
{
	m_viewSwitchNoise.Release();
	GET_SINGLE(SceneManager)->Release();
	GET_SINGLE(SubWindowManager)->Release();
	GET_SINGLE(ResourceManager)->Release();
	ReleaseBackBuffer();
	::ReleaseDC(m_hWnd, m_hDC);
}


void Core::ReleaseBackBuffer()
{
	if (m_hAlphaDC != nullptr && m_hOldAlphaBit != nullptr)
		::SelectObject(m_hAlphaDC, m_hOldAlphaBit);
	::DeleteObject(m_hAlphaBit);
	::DeleteDC(m_hAlphaDC);
	m_hAlphaBit = nullptr;
	m_hOldAlphaBit = nullptr;
	m_hAlphaDC = nullptr;

	if (m_hTempDC != nullptr && m_hOldTempBit != nullptr)
		::SelectObject(m_hTempDC, m_hOldTempBit);
	::DeleteObject(m_hTempBit);
	::DeleteDC(m_hTempDC);
	m_hTempBit = nullptr;
	m_hOldTempBit = nullptr;
	m_hTempDC = nullptr;

	if (m_hBackDC != nullptr && m_hOldBackBit != nullptr)
		::SelectObject(m_hBackDC, m_hOldBackBit);
	::DeleteObject(m_hBackBit);
	::DeleteDC(m_hBackDC);
	m_hBackBit = nullptr;
	m_hOldBackBit = nullptr;
	m_hBackDC = nullptr;

	if (m_hBackgroundDC != nullptr && m_hOldBackgroundBitmap != nullptr)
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
	m_hOldBackBit = static_cast<HBITMAP>(::SelectObject(m_hBackDC, m_hBackBit));

	m_hTempBit = ::CreateCompatibleBitmap(m_hDC, WINDOW_WIDTH, WINDOW_HEIGHT);
	m_hTempDC = ::CreateCompatibleDC(m_hDC);
	m_hOldTempBit = static_cast<HBITMAP>(::SelectObject(m_hTempDC, m_hTempBit));

	m_hAlphaBit = ::CreateCompatibleBitmap(m_hDC, 1, 1);
	m_hAlphaDC = ::CreateCompatibleDC(m_hDC);
	m_hOldAlphaBit = static_cast<HBITMAP>(::SelectObject(m_hAlphaDC, m_hAlphaBit));

	int screenWidth = ::GetSystemMetrics(SM_CXSCREEN);
	int screenHeight = ::GetSystemMetrics(SM_CYSCREEN);

	m_hBackgroundDC = ::CreateCompatibleDC(m_hDC);
	m_hBackgroundBitmap = ::CreateCompatibleBitmap(
		m_hDC, screenWidth, screenHeight);
	m_hOldBackgroundBitmap = static_cast<HBITMAP>(::SelectObject(
		m_hBackgroundDC, m_hBackgroundBitmap));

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
	// 백 버퍼 초기화.
	if (m_isPackMode)
	{
		::PatBlt(
			m_hBackDC, 0, 0,
			WINDOW_WIDTH, WINDOW_HEIGHT,
			BLACKNESS);
	}
	else
	{
		::BitBlt(
			m_hBackDC, 0, 0,
			WINDOW_WIDTH, WINDOW_HEIGHT,
			m_hBackgroundDC, 0, 0,
			SRCCOPY);
	}

	// 두 모드 모두 백 버퍼에는 맵과 잭을 그림.
	GET_SINGLE(SceneManager)->Render(m_hBackDC);

	if (m_isPackMode)
	{
		// 팩 모드에서는 실제 메인 창만 검게 표시.
		::PatBlt(
			m_hDC, 0, 0,
			WINDOW_WIDTH * SCALE,
			WINDOW_HEIGHT * SCALE,
			BLACKNESS);
	}
	else
	{
		::StretchBlt(
			m_hDC, 0, 0,
			WINDOW_WIDTH * SCALE,
			WINDOW_HEIGHT * SCALE,
			m_hBackDC, 0, 0,
			WINDOW_WIDTH, WINDOW_HEIGHT,
			SRCCOPY);
	}

	RECT mainArea = {};

	if (::GetClientRect(m_hWnd, &mainArea))
	{
		m_viewSwitchNoise.Render(m_hDC, mainArea);
		GET_SINGLE(SubWindowManager)->RenderSettingsOverlay(m_hDC, mainArea);
	}

	GET_SINGLE(SceneManager)->NotifyFramePresented();

	//창 렌더
	GET_SINGLE(SubWindowManager)->Render();

	DrawCctvWindow();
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

void Core::SetPackMode(bool enabled)
{
	m_isPackMode = enabled;

	if (enabled)
	{
		// 전환한 첫 프레임에도 현재 마우스 위치 사용.
		m_cctvCenter = Input::GetMousePos();
	}
	else
	{
		if (::IsWindow(m_hCctvWnd))
			::ShowWindow(m_hCctvWnd, SW_HIDE);
	}
}

void Core::DrawCctvWindow()
{
	if (!m_isPackMode ||!::IsWindow(m_hCctvWnd) ||m_hBackDC == nullptr
		|| m_viewSwitchNoise.IsPlaying())
		return;

	// 메인 창의 내부 크기
	RECT mainClient = {};
	::GetClientRect(m_hWnd, &mainClient);

	int mainWidth = mainClient.right - mainClient.left;
	int mainHeight = mainClient.bottom - mainClient.top;

	if (mainWidth <= 0 || mainHeight <= 0)
		return;

	int width = std::min(CCTV_WIDTH, mainWidth);
	int height = std::min(CCTV_HEIGHT, mainHeight);

	// 백 버퍼 좌표 → 실제 창 내부 픽셀 좌표
	float outputScaleX = //SCALE 값에 따라 실제 백버퍼 크기와 다를 수 있기 때문에 스케일 값 계산.
		static_cast<float>(mainWidth) / WINDOW_WIDTH;
	float outputScaleY =
		static_cast<float>(mainHeight) / WINDOW_HEIGHT;
	int centerX =
		(int)std::lround(m_cctvCenter.x * outputScaleX);
	int centerY =
		(int)std::lround(m_cctvCenter.y * outputScaleY);

	// CCTV가 메인 화면 밖으로 나가지 않도록.
	int left = std::clamp(
		centerX - width / 2,
		0, mainWidth - width);

	int top = std::clamp(
		centerY - height / 2,
		0, mainHeight - height);

	// 메인 창 내부 좌표 → 모니터 화면 좌표
	POINT windowPosition = { left, top };
	::ClientToScreen(m_hWnd, &windowPosition);

	// 실제 위치나 크기가 달라졌을 때만 창 이동
	RECT currentRect = {};
	::GetWindowRect(m_hCctvWnd, &currentRect);

	bool positionChanged =
		currentRect.left != windowPosition.x ||
		currentRect.top != windowPosition.y ||
		currentRect.right - currentRect.left != width ||
		currentRect.bottom - currentRect.top != height;

	if (positionChanged || !::IsWindowVisible(m_hCctvWnd))
	{
		::SetWindowPos(
			m_hCctvWnd,
			nullptr,
			windowPosition.x,
			windowPosition.y,
			width,
			height,
			SWP_NOZORDER | SWP_NOACTIVATE | SWP_SHOWWINDOW);
	}

	// CCTV 아래에 해당하는 백 버퍼 영역
	float sourceScaleX =
		static_cast<float>(WINDOW_WIDTH) / mainWidth;

	float sourceScaleY =
		static_cast<float>(WINDOW_HEIGHT) / mainHeight;

	int srcLeft =
		(int)std::lround(left * sourceScaleX);
	int srcTop =
		(int)std::lround(top * sourceScaleY);
	int srcRight =
		(int)std::lround((left + width) * sourceScaleX);
	int srcBottom =
		(int)std::lround((top + height) * sourceScaleY);

	HDC cctvDC = ::GetDC(m_hCctvWnd);

	if (cctvDC == nullptr)
		return;

	::SetStretchBltMode(cctvDC, COLORONCOLOR);

	::StretchBlt(
		cctvDC,
		0, 0, width, height,
		m_hBackDC,
		srcLeft, srcTop,
		srcRight - srcLeft,
		srcBottom - srcTop,
		SRCCOPY);

	::ReleaseDC(m_hCctvWnd, cctvDC);
}

void Core::GameLoop()
{
	MainUpdate();
	MainRender();
}



