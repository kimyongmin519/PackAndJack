#pragma once
#include "Object.h"

class Camera;

class Pack : public Object
{
public:
    void Update() override;

    void SetCamera(const Camera* camera)
    {
        m_camera = camera;
    }

    void SetControlEnabled(bool enabled)
    {
        m_controlEnabled = enabled;
    }

private:
    const Camera* m_camera = nullptr;
    bool m_controlEnabled = false;
};