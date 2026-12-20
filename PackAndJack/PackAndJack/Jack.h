#pragma once
#include "Object.h"
#include "CircleCollider.h"
#include "Enums.h"
#include <functional>

class Camera;
class Texture;
class Animator;
class Jack :public Object
{
public:
	Jack();

    void Update() override;
    void Render(HDC hdc) override;
    void ToggleItem();
    void PlayCollectAnimation();
    void SetCamera(const Camera* camera);
    void UpdateDetection(int observerCount, float deltaTime);
    float GetDetection() const { return m_detection; }

    void OnCollisionEnter(Collider* other) override;
    void OnCollisionStay(Collider* other) override;
public:
    void SetMoveSpeed(float moveSpeed)
    {
        m_moveSpeed = moveSpeed;
    }
    void SetMoveEnabled(bool enabled)
    {
        m_moveEnabled = enabled;
    }
    EquimentType GetEquippedItem() const
    {
        return m_equippedItem;
    }
    bool IsFlashlightEquipped() const
    {
        return m_equippedItem == EquimentType::Flashlight;
    }
    bool CanCollectValuables() const
    {
        return m_moveEnabled &&
            m_equippedItem == EquimentType::MoneyBag;
    }
    void SetGuardContactCallback(const std::function<void()>& callback)
    {
        m_guardContactCallback = callback;
    }
private:
    const Camera* m_camera = nullptr;

    Texture* m_jackTex = nullptr;
    float m_moveSpeed = 150.f;
    float m_detection = 0.f;
    CircleCollider* m_collider;
    bool m_moveEnabled = true;

private:
    EquimentType m_equippedItem = EquimentType::Flashlight;
    
    Animator* m_animator = nullptr;
    Texture* m_flashlightTex = nullptr;
    Texture* m_moneyBagTex = nullptr;

    void RenderEquipment(HDC hdc);

    std::function<void()> m_guardContactCallback;
};

