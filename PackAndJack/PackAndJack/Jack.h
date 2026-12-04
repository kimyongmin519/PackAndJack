#pragma once
#include "Object.h"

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

private:
    const Camera* m_camera = nullptr;

    Texture* m_jackTex = nullptr;
    float m_moveSpeed = 200.f;
};

