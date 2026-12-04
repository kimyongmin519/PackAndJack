#include "pch.h"
#include "Jack.h"
#include "ResourceManager.h"
#include "Texture.h"
#include "Camera.h"

Jack::Jack()
{
    m_jackTex = GET_SINGLE(ResourceManager)->GetTexture(L"Jack");

    float jackScale = 0.75;
    SetSize({ m_jackTex->GetWidth() * jackScale, m_jackTex->GetHeight() * jackScale });
}

void Jack::Update()
{
    Vec2 direction = {};

    if (GET_KEY(Key::W)) direction.y -= 1.f;
    if (GET_KEY(Key::S)) direction.y += 1.f;
    if (GET_KEY(Key::A)) direction.x -= 1.f;
    if (GET_KEY(Key::D)) direction.x += 1.f;

    //맵 경계 제한 + 이동
    Translate(direction.Normalized() * m_moveSpeed * fDT);

    Vec2 position = GetPos();
    Vec2 harfSize = GetSize() / 2.f;

    position.x = std::clamp(position.x, harfSize.x, MAP_WIDTH - harfSize.x);
    position.y = std::clamp(position.y, harfSize.y, MAP_HEIGHT - harfSize.y);

    SetPos(position);

    //마우스를 바라보게 회전 시키기.
    Vec2 mouseWorldPosition = Input::GetMousePos();

    if (m_camera != nullptr)
    {
        mouseWorldPosition = m_camera->ScreenToWorld(mouseWorldPosition);
    }

    Vec2 lookDirection = mouseWorldPosition - GetPos();

    if (lookDirection.LengthSquared() > 0.001f)
    {
        float mouseAngle = RadToDeg(lookDirection.Angle());
        SetAngle(mouseAngle - 90.f);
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
}