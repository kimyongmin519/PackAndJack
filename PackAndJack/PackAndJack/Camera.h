#pragma once
#include "Defines.h"
#include "Object.h" 
#include "Vec2.h"   

class Camera
{
public:
    void SetTarget(const Object* target)
    {
        m_target = target;
    }

    Vec2 GetCenter() const
    {
        Vec2 center = m_target
            ? m_target->GetPos()
            : m_position;

        Vec2 halfView = m_viewSize / 2.f;

        if (m_viewSize.x >= MAP_WIDTH)
            center.x = MAP_WIDTH / 2.f;
        else
        {
            center.x = std::clamp(center.x,halfView.x,MAP_WIDTH - halfView.x);
        }

        if (m_viewSize.y >= MAP_HEIGHT)
            center.y = MAP_HEIGHT / 2.f;
        else
            center.y = std::clamp(center.y, halfView.y, MAP_HEIGHT - halfView.y);

        return center;
    }

    Vec2 GetViewSize() const
    {
        return m_viewSize;
    }

    Vec2 GetViewLeftTopWorld() const
    {
        return GetCenter() - m_viewSize / 2.f;
    }

    float GetZoom() const
    {
        return WINDOW_WIDTH / m_viewSize.x;
    }

    Vec2 WorldToScreen(Vec2 worldPosition) const //두 함수 둘다 카메라에서의 위치와 월드에서의 위치를 구분 짓고 활용하기 위한 함수.
    {
        return (worldPosition - GetViewLeftTopWorld()) * GetZoom();
    }

    Vec2 ScreenToWorld(Vec2 screenPosition) const
    {
        return screenPosition / GetZoom() + GetViewLeftTopWorld();
    }

    void SetPosition(Vec2 position)
    {
        m_position = position;
    }

    void SetViewSize(Vec2 viewSize)
    {
        m_viewSize = viewSize;
    }

private:
    const Object* m_target = nullptr; //const를 통해 객체에 접근하는 것은 가능하지만 수정을 하지 못하게 참조만 하도록.

    Vec2 m_position = {}; //따라갈 타겟이 없을 때 카메라가 있을 포지션.
    Vec2 m_viewSize = { 1280.f, 720.f }; //카메라가 한번에 볼 수 있는 크기.
};