#include "pch.h"
#include "MoveTween.h"

void MoveTween::DoMove(Vec2 start,Vec2 end ,float duration,EaseFunction easing)
{
    m_start = start;
    m_destination = end;

    m_elapsed = 0.f;
    m_duration = std::max(duration, 0.f);

    m_easing = easing != nullptr
        ? easing
        : Ease::Linear;

    m_value = m_duration > 0.f
        ? m_start
        : m_destination;
}

Vec2 MoveTween::Update(float dt)
{
    if (!IsPlaying())
        return m_value;

    m_elapsed = std::min(m_elapsed + std::max(dt, 0.f),m_duration);

    const float t = m_elapsed / m_duration;
    const float easedT = m_easing(t);

    m_value = m_start + (m_destination - m_start) * easedT;

    if (!IsPlaying())
        m_value = m_destination;

    return m_value;
}