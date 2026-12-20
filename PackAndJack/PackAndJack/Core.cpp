#include "pch.h"
#include "Core.h"
#include "SceneManager.h"
#include "ResourceManager.h"
#include "CollisionManager.h"
#include "SoundManager.h"
#include "SubWindowManager.h"
#include <cmath>

void Core::MainUpdate()
{
	Time::Update();
	Input::Update();
	if (m_chaseWarningActive)
	{
		m_chaseWarningElapsed = std::fmod(
			m_chaseWarningElapsed + Time::GetUnscaledDT(), 1.f);

		const bool warningVisible = m_chaseWarningElapsed < 0.5f;
		if (warningVisible && !m_chaseWarningVisible)
			GET_SINGLE(SoundManager)->Play("Emergency");

		m_chaseWarningVisible = warningVisible;
	}
	else
	{
		m_chaseWarningVisible = false;
	}

	if (GET_SINGLE(SubWindowManager)->UpdateSettings(Time::GetUnscaledDT()))
	{
		GET_SINGLE(SoundManager)->Update();
		return;
	}

	m_viewSwitchNoise.Update(Time::GetUnscaledDT());
	// ���� ����
	GET_SINGLE(SceneManager)->Update();
	// ����: ���� �ð���ŭ 1/60�ʾ�(���� �������� �⺻�� 60)
	m_physicsAccum += fDT;
	while (m_physicsAccum >= FIXED_DT)
	{
		// �� -> �ӵ� -> ��ġ (�̰� �����Ѵٰ� �Ѵ�)
		GET_SINGLE(SceneManager)->FixedUpdate(FIXED_DT);
		// ��ħ -> �о��(Resolve) -> Enter/Stay/Exit
		GET_SINGLE(CollisionManager)->Update();
		m_physicsAccum -= FIXED_DT;
	}
	// �����̺�Ʈ ó��
	GET_SINGLE(SceneManager)->Flush();
	// ������ ��û�� Sound��û �ؿ��� �޾��ֱ�
	GET_SINGLE(SoundManager)->Update();
}
bool Core::Init(HWND hWnd, HWND cctvWnd)
{
	//�ھ�� �Ŵ������̶� ������ �Ǵ� �ֵ��� Init�����ش�.
	m_hWnd = hWnd;
	m_hDC = ::GetDC(m_hWnd);
	::SetStretchBltMode(m_hDC, COLORONCOLOR);
	m_hCctvWnd = cctvWnd;

	Time::Init();
	GET_SINGLE(ResourceManager)->Init();
	GET_SINGLE(SoundManager)->Init();
	GET_SINGLE(SceneManager)->Init();
	CreateBackBuffer();

	if (!m_viewSwitchNoise.Init(m_hDC))
	{
		CleanUp();
		return false;
	}

	std::srand(static_cast<unsigned int>(std::time(nullptr)));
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
	m_gageShake.Stop();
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

	// ��� �� ���ۿ� �ѹ� ��ĥ���ֱ�
	{
		GDISelector bgSelector(m_hBackgroundDC, BrushType::BGBrush);

		::PatBlt(
			m_hBackgroundDC, 0, 0,
			screenWidth, screenHeight,
			PATCOPY);
	}

	//// ��Ƽ ������ ����
	//m_hBackBit = ::CreateCompatibleBitmap(m_hDC, WINDOW_WIDTH + MAIN_OFFSET, WINDOW_HEIGHT);
	//m_hBackDC = ::CreateCompatibleDC(m_hDC);
	//::SelectObject(m_hBackDC, m_hBackBit);
	//::SetViewportOrgEx(m_hBackDC, MAIN_OFFSET, 0, nullptr);
}

void Core::MainRender()
{
	// �� ���� �ʱ�ȭ.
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

	// �� ��� ��� �� ���ۿ��� �ʰ� ���� �׸�.
	GET_SINGLE(SceneManager)->Render(m_hBackDC);

	if (m_isPackMode)
	{
		// �� ��忡���� ���� ���� â�� �˰� ǥ��.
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
		if (m_chaseWarningActive && m_chaseWarningElapsed < 0.5f)
		{
			const Vec2 size = {
				mainArea.right - mainArea.left,
				mainArea.bottom - mainArea.top
			};

			Utils::DrawAlpha(m_hDC, size / 2.f, size, RGB(220, 25, 25), 72);
		}

		m_viewSwitchNoise.Render(m_hDC, mainArea);
		GET_SINGLE(SubWindowManager)->RenderSettingsOverlay(m_hDC, mainArea);
	}

	GET_SINGLE(SceneManager)->NotifyFramePresented();

	//â ����
	DrawCctvWindow();
	GET_SINGLE(SubWindowManager)->Render();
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
		// ��ȯ�� ù �����ӿ��� ���� ���콺 ��ġ ���.
		m_cctvCenter = Input::GetMousePos();
	}
	else
	{
		if (::IsWindow(m_hCctvWnd))
			::ShowWindow(m_hCctvWnd, SW_HIDE);
	}
	GET_SINGLE(SubWindowManager)->SetVisible(SubWindowType::CctvBattery, false);
}

void Core::DrawCctvWindow()
{
	if (!m_isPackMode ||!::IsWindow(m_hCctvWnd) ||m_hBackDC == nullptr
		|| m_viewSwitchNoise.IsPlaying())
		return;

	// ���� â�� ���� ũ��
	RECT mainClient = {};
	::GetClientRect(m_hWnd, &mainClient);

	int mainWidth = mainClient.right - mainClient.left;
	int mainHeight = mainClient.bottom - mainClient.top;
	const int availableHeight = mainHeight - CCTV_BATTERY_HEIGHT;

	if (mainWidth <= 0 || availableHeight <= 0)
		return;

	int width = std::min(CCTV_WIDTH, mainWidth);
	int height = std::min(CCTV_HEIGHT, availableHeight);

	// �� ���� ��ǥ �� ���� â ���� �ȼ� ��ǥ
	float outputScaleX = //SCALE ���� ���� ���� ����� ũ��� �ٸ� �� �ֱ� ������ ������ �� ���.
		static_cast<float>(mainWidth) / WINDOW_WIDTH;
	float outputScaleY =
		static_cast<float>(mainHeight) / WINDOW_HEIGHT;
	int centerX =
		(int)std::lround(m_cctvCenter.x * outputScaleX);
	int centerY =
		(int)std::lround(m_cctvCenter.y * outputScaleY);

	// CCTV�� ���� ȭ�� ������ ������ �ʵ���.
	int left = std::clamp(
		centerX - width / 2,
		0, mainWidth - width);

	int top = std::clamp(
		centerY - height / 2,
		CCTV_BATTERY_HEIGHT, mainHeight - height);

	// ���� â ���� ��ǥ �� ����� ȭ�� ��ǥ
	POINT windowPosition = { left, top };
	::ClientToScreen(m_hWnd, &windowPosition);

	// ���� ��ġ�� ũ�Ⱑ �޶����� ���� â �̵�
	RECT currentRect = {};
	::GetWindowRect(m_hCctvWnd, &currentRect);

	bool positionChanged =
		currentRect.left != windowPosition.x ||
		currentRect.top != windowPosition.y ||
		currentRect.right - currentRect.left != width ||
		currentRect.bottom - currentRect.top != height;

	const HWND batteryWindow =
		GET_SINGLE(SubWindowManager)->GetWindow(SubWindowType::CctvBattery);

	if (positionChanged || !::IsWindowVisible(batteryWindow))
	{
		::SetWindowPos(
			batteryWindow, nullptr,
			windowPosition.x, windowPosition.y - CCTV_BATTERY_HEIGHT,
			width, CCTV_BATTERY_HEIGHT,
			SWP_NOZORDER | SWP_NOACTIVATE | SWP_SHOWWINDOW);
	}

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

	// CCTV �Ʒ��� �ش��ϴ� �� ���� ����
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

void Core::PlayWindowShake(HWND window, float duration, float amplitude)
{
	m_windowShake.Play(window, duration, amplitude);
}

void Core::SetGageShake(float detection)
{
	const HWND gageWindow =
		GET_SINGLE(SubWindowManager)->GetWindow(SubWindowType::Gage);

	constexpr float MAX_GAGE_SHAKE = 10.f;
	m_gageShake.SetContinuous(gageWindow, detection * MAX_GAGE_SHAKE);
}

void Core::GameLoop()
{
	MainUpdate();
	MainRender();
	m_windowShake.Update(Time::GetUnscaledDT());
	m_gageShake.Update(Time::GetUnscaledDT());
}



