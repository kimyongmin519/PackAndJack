#pragma once
#include "Vec2.h"
#include "Ease.h"

class Vec2Tween
{
public:
    using EaseFunction = float (*)(float); //함수 포인터 정?의

    //해당 좌표까지 이동
    void Start(Vec2 start, Vec2 end ,float duration,EaseFunction easing = Ease::InOutCubic);

    //시작점에서 해당 이동량 만큼 이동
    void StartBy( Vec2 start, Vec2 offset, float duration, EaseFunction easing = Ease::InOutCubic)
    {
        Start(start, start + offset, duration, easing);
    }

    Vec2 Update(float dt);

    Vec2 GetValue() const
    {
        return m_value;
    }

    bool IsPlaying() const
    {
        return m_elapsed < m_duration;
    }

private:
    Vec2 m_start = {};
    Vec2 m_destination = {};
    Vec2 m_value = {};

    float m_elapsed = 0.f;
    float m_duration = 0.f;

    EaseFunction m_easing = Ease::Linear;
};