#pragma once
#include "Object.h"
#include "CircleCollider.h"
#include "Enums.h"

class Camera;
class Texture;
class Jack :public Object
{
public:
	Jack();

    void Update() override;
    void Render(HDC hdc) override;
    void ToggleItem();
public:
    void SetCamera(const Camera* camera)
    {
        m_camera = camera;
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
private:
    const Camera* m_camera = nullptr;

    Texture* m_jackTex = nullptr;
    float m_moveSpeed = 225.f;
    CircleCollider* m_collider;
    bool m_moveEnabled = true;

private:
    EquimentType m_equippedItem = EquimentType::Flashlight;
    
    Texture* m_flashlightTex = nullptr;
    Texture* m_moneyBagTex = nullptr;

    void RenderEquipment(HDC hdc);
};

