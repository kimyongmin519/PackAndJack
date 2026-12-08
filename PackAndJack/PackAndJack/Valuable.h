#pragma once
#include "Object.h"

static constexpr float INTERACT_DISTANCE = 100.f;

static constexpr float PROGRESS_BAR_WIDTH = 64.f;
static constexpr float PROGRESS_BAR_HEIGHT = 8.f;
static constexpr float PROGRESS_BAR_GAP = 10.f;

class Jack;
class Camera;
class Valuable : public Object
{
public:
	void Update() override;
	void Render(HDC hdc) override;

    void SetJack(const Jack* jack)
    {
        m_jack = jack;
    }
    void SetCamera(const Camera* camera)
    {
        m_camera = camera;
    }

    bool IsCollected() const
    {
        return m_collected;
    }

private:
    bool CanInteract() const;
    void RenderProgressBar(HDC hdc);

private:
    static constexpr float COLLECT_DURATION = 1.f;

    const Jack* m_jack = nullptr;
    const Camera* m_camera = nullptr;

    float m_collectElapsed = 0.f;
    bool m_collected = false;
};

