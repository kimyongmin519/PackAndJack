#pragma once
#include "Object.h"
#include <vector>
#include <cstddef>

class CircleCollider;
class Camera;
class Texture;
class Guard : public Object
{
public:
    Guard();
    void Render(HDC hdc) override;
    void Update() override;
    void SetPath(const std::vector<Vec2>& path, bool loop = false);
    bool CanSeePlayer(const Object& player) const;
public:
    void SetCamera(const Camera* camera)
    {
        m_camera = camera;
    }
private:
    void FaceNextPoint();
private:
    const Camera* m_camera = nullptr;
    const Texture* m_texture = nullptr;

    std::vector<Vec2> m_path;
    std::size_t m_nextPointIndex = 0;
    float m_moveSpeed = 125.f;
    bool m_loopPath = false;

    void RenderSight(HDC hdc) const;

    static constexpr float SIGHT_ANGLE = 70.f;
    static constexpr float SIGHT_DISTANCE = 400;
    static constexpr int SIGHT_STEPS = 40;

    CircleCollider* m_collider = nullptr;
};

