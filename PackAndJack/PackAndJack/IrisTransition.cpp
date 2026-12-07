#include "pch.h"
#include "IrisTransition.h"
#include "Ease.h"
#include "ResourceManager.h"
#include <algorithm>
#include <cmath>

void IrisTransition::BeginClose(Vec2 screenSize, float duration)
{
	if (m_state != State::Idle)
		return;

	m_center = screenSize * 0.5f;

	m_maxRadius = std::sqrt(m_center.x * m_center.x +
		m_center.y * m_center.y) + 1.f;

	m_radius = m_maxRadius;

	m_elapsed = 0.f;
	m_duration = std::max(duration, 0.001f);

	m_state = State::Closing;
}

void IrisTransition::BeginOpen(float duration)
{
	if (m_state != State::Covered)
		return;

	m_radius = 0.f;

	m_elapsed = 0.f;
	m_duration = std::max(duration, 0.001f);

	m_state = State::Opening;
}

void IrisTransition::Update(float dt)
{
	if (m_state != State::Closing && m_state != State::Opening)
		return;

	m_elapsed = std::min(m_elapsed + std::max(dt, 0.f), m_duration);

	const float t = m_elapsed / m_duration;

	if (m_state == State::Closing)
	{
		const float easedT = Ease::Linear(t);

		m_radius = m_maxRadius * (1.f - easedT);

		if (m_elapsed >= m_duration)
		{
			m_radius = 0.f;
			m_state = State::Covered;
		}
	}
	else
	{
		const float easedT = Ease::Linear(t);

		m_radius = m_maxRadius * easedT;

		if (m_elapsed >= m_duration)
		{
			m_radius = m_maxRadius;
			m_state = State::Idle;
		}
	}
}

void IrisTransition::Render(HDC hdc, const RECT& area) const
{
	if (m_state == State::Idle)
		return;

	HBRUSH blackBrush = GET_SINGLE(ResourceManager)->GetBrush(BrushType::Black);

	//완전히 닫혔으면 전체를 검게 칠한다.
	if (m_state == State::Covered || m_radius <= 0.f)
	{
		::FillRect(hdc, &area, blackBrush);
		return;
	}

	//보이는 화면 영역
	HRGN circleRegion = ::CreateEllipticRgn(
		static_cast<int>(std::floor(m_center.x - m_radius)),
		static_cast<int>(std::floor(m_center.y - m_radius)),
		static_cast<int>(std::ceil(m_center.x + m_radius)),
		static_cast<int>(std::ceil(m_center.y + m_radius)));

	if (circleRegion == nullptr)
		return;

	//화면 전체 영역
	HRGN darkRegion = ::CreateRectRgn(area.left,area.top,area.right,area.bottom);

	//병합.
	int result = ::CombineRgn(darkRegion,darkRegion,circleRegion,RGN_DIFF);

	if (result != ERROR)
	{
		::FillRgn(hdc, darkRegion, blackBrush);
	}

	::DeleteObject(darkRegion);
	::DeleteObject(circleRegion);
}
