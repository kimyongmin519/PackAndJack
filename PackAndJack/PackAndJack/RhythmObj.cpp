#include "pch.h"
#include "RhythmObj.h"
#include "Texture.h"
#include "ResourceManager.h"
#include "Core.h"

RhythmObj::~RhythmObj()
{
    ReleaseRotationCache();
}

void RhythmObj::InitRotationCache(HDC refDC)
{
    if (refDC == nullptr || m_tex == nullptr ||
        m_baseSize.x <= 0.f || m_baseSize.y <= 0.f)
        return;

    const Vec2 cacheSize = GetRotatedCacheSize();
    const int width = static_cast<int>(cacheSize.x);
    const int height = static_cast<int>(cacheSize.y);

    HDC cacheDC = ::CreateCompatibleDC(refDC);
    if (cacheDC == nullptr)
        return;

    HBITMAP cacheBitmap = ::CreateCompatibleBitmap(refDC, width, height);
    if (cacheBitmap == nullptr)
    {
        ::DeleteDC(cacheDC);
        return;
    }

    HBITMAP oldBitmap = static_cast<HBITMAP>(
        ::SelectObject(cacheDC, cacheBitmap));
    if (oldBitmap == nullptr)
    {
        ::DeleteObject(cacheBitmap);
        ::DeleteDC(cacheDC);
        return;
    }

    const RECT area = { 0, 0, width, height };
    HBRUSH pinkBrush = GET_SINGLE(ResourceManager)->GetBrush(BrushType::Pink);
    ::FillRect(cacheDC, &area, pinkBrush);

    Utils::DrawTextureRotated(
        cacheDC, m_tex, cacheSize / 2.f, m_baseSize, GetAngle());

    m_hRotationCacheDC = cacheDC;
    m_hRotationCacheBitmap = cacheBitmap;
    m_hOldRotationCacheBitmap = oldBitmap;
    m_rotationCacheSize = cacheSize;
}

void RhythmObj::ReleaseRotationCache()
{
    if (m_hRotationCacheDC != nullptr &&
        m_hOldRotationCacheBitmap != nullptr)
    {
        ::SelectObject(m_hRotationCacheDC, m_hOldRotationCacheBitmap);
    }

    if (m_hRotationCacheBitmap != nullptr)
        ::DeleteObject(m_hRotationCacheBitmap);

    if (m_hRotationCacheDC != nullptr)
        ::DeleteDC(m_hRotationCacheDC);

    m_hOldRotationCacheBitmap = nullptr;
    m_hRotationCacheBitmap = nullptr;
    m_hRotationCacheDC = nullptr;
    m_rotationCacheSize = {};
}

Vec2 RhythmObj::GetRotatedCacheSize() const
{
    const float radian = DegToRad(GetAngle());
    const float cosAngle = std::abs(std::cos(radian));
    const float sinAngle = std::abs(std::sin(radian));

    const float width = m_baseSize.x * cosAngle + m_baseSize.y * sinAngle;
    const float height = m_baseSize.x * sinAngle + m_baseSize.y * cosAngle;

    return { std::ceil(width), std::ceil(height) };
}

void RhythmObj::StartSizeTween(Vec2 targetSize, float duration, Vec2Tween::EaseFunction easing)
{
	m_sizeTween.Start(GetSize(), targetSize, duration, easing);
	SetSize(m_sizeTween.GetValue());
}

void RhythmObj::Update()
{
    float remainingTime = fDT; //이번 프레임이 처리할 시간을 가져온다.

    while (remainingTime > 0.f)
    {
        const float boundaryTime = m_isGrowing //지금 확대 중이냐에 따라 계속 확대 : 인터벌 대기로 나누니다.
            ? GROW_DURATION : BEAT_INTERVAL;

        const float stepTime = std::min(
            remainingTime, boundaryTime - m_elapsed); //남은 시간까지만 제한할려고

        Vec2 targetSize = { m_baseSize.x, m_sizeTween.Update(stepTime).y };
        if (m_sizeTween.IsPlaying())
            SetSize(targetSize);

        m_elapsed += stepTime;
        remainingTime -= stepTime;

        if (m_elapsed >= boundaryTime)
        {
            if (m_isGrowing)
            {
                m_isGrowing = false;

                StartSizeTween(
                    m_baseSize, RETURN_DURATION, Ease::OutCubic);
            }
            else
            {
                m_elapsed = 0.f;
                m_isGrowing = true;

                SetSize(m_baseSize);

                StartSizeTween(
                    m_baseSize * POP_SCALE, GROW_DURATION, Ease::OutCubic);
            }
        }
    }
}

void RhythmObj::Render(HDC hdc)
{
    if (m_hRotationCacheDC == nullptr)
    {
        Utils::DrawTextureRotated(
            hdc, m_tex, GetPos(), GetSize(), GetAngle());
        return;
    }

    const Vec2 size = GetSize();
    const Vec2 drawSize = {
        m_rotationCacheSize.x * (size.x / m_baseSize.x),
        m_rotationCacheSize.y * (size.y / m_baseSize.y)
    };

    const RECT area = Utils::MakeRect(GetPos(), drawSize);

    ::TransparentBlt(
        hdc,
        area.left, area.top,
        area.right - area.left, area.bottom - area.top,
        m_hRotationCacheDC,
        0, 0,
        static_cast<int>(m_rotationCacheSize.x),
        static_cast<int>(m_rotationCacheSize.y),
        RGB(255, 0, 255));
}

void RhythmObj::StartRhythm(Vec2 baseSize)
{
    m_baseSize = baseSize;
    InitRotationCache(GET_SINGLE(Core)->GetMainDC());
    m_elapsed = 0.f;
    m_rhythmPlaying = true;
    m_isGrowing = true;

    SetSize(m_baseSize);

    StartSizeTween( m_baseSize * POP_SCALE,
        GROW_DURATION,Ease::OutCubic);

}