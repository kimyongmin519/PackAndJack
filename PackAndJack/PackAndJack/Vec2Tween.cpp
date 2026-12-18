#include "pch.h"
#include "Vec2Tween.h"

void Vec2Tween::Start(Vec2 start,Vec2 end ,float duration, EaseFunction easing)
{
    m_start = start;
    m_destination = end;

    m_elapsed = 0.f;
    m_duration = std::max(duration, 0.f);

    m_easing = easing != nullptr ? easing : Ease::Linear;

    m_value = m_duration > 0.f ? m_start : m_destination;
}

//업데이트가 매번 이징밸류를 뱉는 방식.
Vec2 Vec2Tween::Update(float dt)
{
    if (!IsPlaying())
        return m_value;

    m_elapsed = std::min(m_elapsed + std::max(dt, 0.f) ,m_duration);

    const float t = m_elapsed / m_duration; //러핑
    const float easedT = m_easing(t);

    m_value = m_start + ((m_destination - m_start) * easedT);

    if (!IsPlaying())
        m_value = m_destination;

    return m_value;
}