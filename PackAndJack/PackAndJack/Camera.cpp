#include "pch.h"
#include "Camera.h"

Vec2 Camera::GetCenter() const
{
	Vec2 center = m_target
		? m_target->GetPos()
		: m_position;

	Vec2 halfView = m_viewSize / 2.f;

    if (m_viewSize.x >= m_mapSize.x)
    {
        center.x = m_mapSize.x / 2.f;
    }
    else
    {
        center.x = std::clamp( center.x, halfView.x, m_mapSize.x - halfView.x);
    }

    if (m_viewSize.y >= m_mapSize.y)
    {
        center.y = m_mapSize.y / 2.f;
    }
    else
    {
        center.y = std::clamp(center.y, halfView.y,m_mapSize.y - halfView.y);
    }

    return center;
}
