#include "pch.h"
#include "Jack.h"
#include "ResourceManager.h"
#include "Texture.h"
#include "Camera.h"
#include "CircleCollider.h"
#include "Rigidbody.h"
#include "Core.h"

Jack::Jack()
{
    m_jackTex = GET_SINGLE(ResourceManager)->GetTexture(L"Jack");

    float jackScale = 0.75;
    SetSize({ m_jackTex->GetWidth() * jackScale, m_jackTex->GetHeight() * jackScale });

    m_collider = AddComponent<CircleCollider>(50.f);
    m_collider->SetTrigger(false);
    Rigidbody* rigidbody = AddComponent<Rigidbody>();

    rigidbody->SetUseGravity(false);
    rigidbody->SetIsKinematic(false);
    rigidbody->SetMass(1.f);
    rigidbody->SetBounce(0.f);
    rigidbody->SetAirDrag(0.f);
    rigidbody->SetFriction(0.f);
}

void Jack::Update()
{
    Vec2 direction = {};

    if (GET_KEY(Key::W)) direction.y -= 1.f;
    if (GET_KEY(Key::S)) direction.y += 1.f;
    if (GET_KEY(Key::A)) direction.x -= 1.f;
    if (GET_KEY(Key::D)) direction.x += 1.f;

    //이동
    if (m_moveEnabled)
    {
        Translate(direction.Normalized() * m_moveSpeed * fDT);
    }

    Vec2 position = GetPos();
    Vec2 harfSize = GetSize() / 2.f;

    if (m_collider != nullptr)
    {
        float radius = m_collider->GetRadius();
        Vec2 position = GetPos();

        position.x = std::clamp(
            position.x, radius, MAP_WIDTH - radius);

        position.y = std::clamp(
            position.y, radius, MAP_HEIGHT - radius);

        SetPos(position);
    }

    //마우스를 바라보게 회전 시키기.
    Vec2 mouseWorldPosition = Input::GetMousePos();

    if (m_camera != nullptr)
    {
        mouseWorldPosition = m_camera->ScreenToWorld(mouseWorldPosition);
    }

    Vec2 lookDirection = mouseWorldPosition - GetPos();

    if (lookDirection.LengthSquared() > 0.001f && !GET_SINGLE(Core)->GetisPackMode())
    {
        float mouseAngle = RadToDeg(lookDirection.Angle());
        SetAngle(mouseAngle - 90.f);
    }

    //몇몇 키?
    if (m_moveEnabled && GET_KEYDOWN(Key::RBUTTON))
    {
        ToggleItem();
    }
}

void Jack::Render(HDC hdc)
{
    Vec2 drawPosition = GetPos();
    Vec2 drawSize = GetSize();

    if (m_camera != nullptr)
    {
        drawPosition = m_camera->WorldToScreen(GetPos());
        drawSize *= m_camera->GetZoom();
    }

    Utils::DrawTextureRotated(hdc, m_jackTex,drawPosition, drawSize, GetAngle());
    RenderEquipment(hdc);
}

void Jack::ToggleItem()
{
    if (IsFlashlightEquipped())
        m_equippedItem = EquimentType::MoneyBag;
    else
        m_equippedItem = EquimentType::Flashlight;

}

void Jack::RenderEquipment(HDC hdc)
{
    Texture* equipmentTex = IsFlashlightEquipped()
        ? m_flashlightTex
        : m_moneyBagTex;

    if (equipmentTex == nullptr || m_camera == nullptr)
        return;

    //잭이 기본 방향을 바라볼 때의 오른손의 위치.
    const Vec2 handOffset = { 30.f,-10.f };
    //오른손의 위치도 잭의 회전에 맞게 회전.
    const Vec2 rotatedOffset = handOffset.Rotated(DegToRad(GetAngle()));

    const Vec2 worldPosition = GetPos() + rotatedOffset;
    const Vec2 screenPosition = m_camera->WorldToScreen(worldPosition);

    //임시 크기
    const Vec2 equipmentSize = { 40.f, 40.f };
    const Vec2 screenSize = equipmentSize * m_camera->GetZoom();

    Utils::DrawTextureRotated(hdc, equipmentTex, screenPosition,
        screenSize, GetAngle());
}
