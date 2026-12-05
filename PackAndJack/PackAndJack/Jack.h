#pragma once
#include "Object.h"
#include "CircleCollider.h"

class Camera;
class Jack :public Object
{
public:
	Jack();

    void Update() override;
    void Render(HDC hdc) override;
public:
    void SetCamera(const Camera* camera)
    {
        m_camera = camera;
    }
    void SetMoveEnabled(bool enabled)
    {
        m_moveEnabled = enabled;
    }
private:
    const Camera* m_camera = nullptr;

    Texture* m_jackTex = nullptr;
    float m_moveSpeed = 200.f;
    CircleCollider* m_collider;
    bool m_moveEnabled = true;
};

