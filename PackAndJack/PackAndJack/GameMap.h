#pragma once
#include "Object.h"

class Camera;
class Texture;
class GameMap : public Object
{
public:
    GameMap();

    void SetCamera(const Camera* camera)
    {
        m_camera = camera;
    }

    void Render(HDC hdc) override;

private:
    Texture* m_texture = nullptr;
    const Camera* m_camera = nullptr;
};

