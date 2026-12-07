#pragma once
#include <Windows.h>
#include "Vec2.h"

class IrisTransition
{
public:
    void BeginClose(Vec2 screenSize,float duration = 0.5f);

    void BeginOpen(float duration = 0.5f);

    void Update(float dt);
    void Render(HDC hdc, const RECT& area) const;

    bool IsActive() const
    {
        return m_state != State::Idle;
    }

    bool IsCovered() const
    {
        return m_state == State::Covered;
    }

private:
    enum class State
    {
        Idle,
        Closing,
        Covered,
        Opening
    };

    State m_state = State::Idle;

    Vec2 m_center = {};

    float m_radius = 0.f;
    float m_maxRadius = 0.f;

    float m_elapsed = 0.f;
    float m_duration = 1.f;
};