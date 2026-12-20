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
    void SetMoveSpeed(float speed)
    {
        m_moveSpeed = speed;
    }
private:
    void FaceNextPoint();
    void UpdateSight();
private:
    const Camera* m_camera = nullptr;
    const Texture* m_texture = nullptr;

    std::vector<Vec2> m_path;
    std::vector<Vec2> m_sightPoints;
    std::size_t m_nextPointIndex = 0;
    float m_moveSpeed = 120.f;
    bool m_loopPath = false;

    void RenderSight(HDC hdc) const;

    static constexpr float SIGHT_ANGLE = 75.f;
    static constexpr float SIGHT_DISTANCE = 400;
    static constexpr int SIGHT_STEPS = 40;

    CircleCollider* m_collider = nullptr;
};

