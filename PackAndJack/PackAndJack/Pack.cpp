#include "pch.h"
#include "Pack.h"
#include "Camera.h"
#include "Core.h"

void Pack::Update()
{
    if (!m_controlEnabled || m_camera == nullptr)
        return;

    Vec2 mouseScreenPosition = Input::GetMousePos();

    GET_SINGLE(Core)->SetCctvCenter(mouseScreenPosition);
    Vec2 mouseWorldPosition = m_camera->ScreenToWorld(mouseScreenPosition); // 팩의 관찰 지점은 월드 좌표로 보관.

    SetPos(mouseWorldPosition);
}