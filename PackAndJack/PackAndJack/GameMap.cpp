#include "pch.h"
#include "GameMap.h"
#include "Camera.h"
#include "ResourceManager.h"
#include "Texture.h"

GameMap::GameMap()
{
    m_texture = GET_SINGLE(ResourceManager)->GetTexture(L"Test_Map");
}

void GameMap::Render(HDC hdc)
{
    if (m_texture == nullptr || m_camera == nullptr)
        return;

    Vec2 viewLeftTop = m_camera->GetViewLeftTop();
    Vec2 viewSize = m_camera->GetViewSize();

    // 맵 
    int srcLeft = std::max(0, (int)std::floor(viewLeftTop.x));
    int srcTop = std::max( 0, (int)std::floor(viewLeftTop.y));
    int srcRight = std::min(m_texture->GetWidth(),(int)std::ceil(viewLeftTop.x + viewSize.x));
    int srcBottom = std::min( m_texture->GetHeight(),(int)std::ceil(viewLeftTop.y + viewSize.y));

    // 카메라가 맵 밖을 보고 있다면 그릴 부분이 없을 수 있음
    if (srcLeft >= srcRight || srcTop >= srcBottom)
        return;

    // 잘라낸 영역이 화면에서 차지할 부분을 세팅하기.
    Vec2 screenLeftTop = m_camera->WorldToScreen(Vec2{ srcLeft, srcTop });

    Vec2 screenRightBottom =m_camera->WorldToScreen(Vec2{ srcRight, srcBottom });

    int dstLeft = (int)std::lround(screenLeftTop.x);
    int dstTop = (int)std::lround(screenLeftTop.y);
    int dstRight = (int)std::lround(screenRightBottom.x);
    int dstBottom = (int)std::lround(screenRightBottom.y);

    ::StretchBlt(hdc,dstLeft, dstTop,dstRight - dstLeft,dstBottom - dstTop,
        m_texture->GetTextureDC(), srcLeft, srcTop,srcRight - srcLeft,srcBottom - srcTop,SRCCOPY);
}