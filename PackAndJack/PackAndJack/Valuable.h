#pragma once
#include "Object.h"
#include "Enums.h"
#include <functional>

static constexpr float INTERACT_DISTANCE = 100.f;

static constexpr float PROGRESS_BAR_WIDTH = 64.f;
static constexpr float PROGRESS_BAR_HEIGHT = 8.f;
static constexpr float PROGRESS_BAR_GAP = 10.f;

class Jack;
class Camera;
class Texture;
class Valuable : public Object
{
public:
    void Init(ValuableType type);
	void Update() override;
	void Render(HDC hdc) override;
    void RenderUI(HDC hdc) override;
    void SetCollectedCallback(const std::function<void(Valuable*)>& callback);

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
    int GetValue() const
    {
        return m_value;
    }

private:
    bool CanInteract() const;
    bool IsMouseOver() const;
    void RenderProgressBar(HDC hdc);

private:
    static constexpr float COLLECT_DURATION = 1.f;

    const Jack* m_jack = nullptr;
    const Camera* m_camera = nullptr;

    std::function<void(Valuable*)> m_onCollected;
    float m_collectElapsed = 0.f;
    bool m_collected = false;

    const Texture* m_texture = nullptr;
    const Texture* m_outlineTexture = nullptr;
    int m_value = 0;
};

