#include "pch.h"
#include "Time.h"
#include "Core.h"
void Time::Init()
{
	//// 시간
	//time();
	//// 1초에 1000
	//GetTickCount64();
	::QueryPerformanceCounter(&m_prevCount);

	//1초에 10000000
	::QueryPerformanceFrequency(&m_frequency);
}

void Time::Update()
{
	::QueryPerformanceCounter(&m_curCount);
	// dt
	m_dT = (float)(m_curCount.QuadPart - m_prevCount.QuadPart)
		/ (float)m_frequency.QuadPart;
	m_prevCount = m_curCount;

	m_unscaledDT = std::min(m_dT, max_dT);

	if (m_dT > max_dT)
		m_dT = max_dT;

	// fps
	++m_frameCount;
	m_fpsTimer += m_dT;
	if (m_fpsTimer >= 1.f)
	{
		m_fps = (UINT)(m_frameCount / m_fpsTimer);
		m_fpsTimer = 0.f;
		m_frameCount = 0;
		// 띄워서 확인하기
		UpdateTitle();
	}
	if (m_hitStopRemain > 0.f)
		m_hitStopRemain -= m_unscaledDT;
	m_dT = (m_hitStopRemain > 0.f) ? 0.f : m_unscaledDT * m_scale;
}

void Time::UpdateTitle()
{
	//wstring strDT = std::to_wstring(m_dT);
	//wstring strFPS = std::to_wstring(m_fps);
	//wstring strTitle = L"FPS: " + strFPS + L" DT: " + strDT;
	wstring strTitle =
		std::format(L"FPS: {0:5} DT: {1:.6f}, Mouse: {2}, {3}"
			, m_fps, m_dT, Input::GetMousePos().x, Input::GetMousePos().y);
	::SetWindowText(GET_SINGLE(Core)->GetHwnd(),
		strTitle.c_str());
}
