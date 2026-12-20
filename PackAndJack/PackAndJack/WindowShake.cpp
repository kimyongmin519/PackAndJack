#include "pch.h"
#include "WindowShake.h"
#include <cmath>
#include <numbers>
#include <limits>

namespace
{
	bool ReadWindowPosition(HWND window, POINT& position)
	{
		RECT rect = {};
		if (!::GetWindowRect(window, &rect))
			return false;

		position = { rect.left, rect.top };

		const LONG_PTR style = ::GetWindowLongPtrW(window, GWL_STYLE);
		if ((style & WS_CHILD) != 0)
			return ::ScreenToClient(::GetParent(window), &position) != FALSE;

		return true;
	}

	bool IsSamePosition(const POINT& first, const POINT& second)
	{
		return first.x == second.x && first.y == second.y;
	}

	bool SetWindowPosition(HWND window, const POINT& position)
	{
		return ::SetWindowPos(window, nullptr, position.x, position.y, 0, 0,
			SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE) != FALSE;
	}
}

void WindowShake::Play(HWND window, float duration, float amplitude)
{
	if (!::IsWindowVisible(window) || ::IsIconic(window) ||
		::IsZoomed(window) || duration <= 0.f || amplitude <= 0.f)
		return;

	Stop();

	POINT position = {};
	if (!ReadWindowPosition(window, position))
		return;

	m_window = window;
	m_basePosition = position;
	m_lastPosition = position;
	m_elapsed = 0.f;
	m_duration = duration;
	m_amplitude = amplitude;
}

void WindowShake::Update(float dt)
{
	if (m_window == nullptr)
		return;

	m_elapsed += dt;
	if (m_elapsed >= m_duration || !::IsWindowVisible(m_window) ||
		::IsIconic(m_window) || ::IsZoomed(m_window))
	{
		Stop();
		return;
	}

	POINT currentPosition = {};
	if (!ReadWindowPosition(m_window, currentPosition))
	{
		m_window = nullptr;
		return;
	}

	// CCTV처럼 다른 코드가 창을 옮겼다면 그 위치를 새 기준으로 사용.
	if (!IsSamePosition(currentPosition, m_lastPosition))
	{
		m_basePosition = currentPosition;
		m_lastPosition = currentPosition;
	}

	const float strength = m_amplitude * (1.f - m_elapsed / m_duration);
	const float phase = 2.f * std::numbers::pi_v<float> *m_elapsed;

	const POINT nextPosition =
	{
		m_basePosition.x + std::lround(std::sin(phase * 19.f) * strength),
		m_basePosition.y + std::lround(std::sin(phase * 23.f) * strength)
	};

	if (IsSamePosition(currentPosition, nextPosition))
		return;

	if (SetWindowPosition(m_window, nextPosition))
		m_lastPosition = nextPosition;
}

void WindowShake::Stop()
{
	if (m_window == nullptr)
		return;

	POINT currentPosition = {};
	if (!::IsIconic(m_window) && !::IsZoomed(m_window) &&
		ReadWindowPosition(m_window, currentPosition) &&
		IsSamePosition(currentPosition, m_lastPosition) &&
		!IsSamePosition(currentPosition, m_basePosition))
	{
		SetWindowPosition(m_window, m_basePosition);
	}

	m_window = nullptr;
}

void WindowShake::SetContinuous(HWND window, float amplitude)
{
	if (amplitude <= 0.f)
	{
		Stop();
		return;
	}

	if (m_window == window)
	{
		m_amplitude = amplitude;
		return;
	}

	Play(window, std::numeric_limits<float>::infinity(), amplitude);
}