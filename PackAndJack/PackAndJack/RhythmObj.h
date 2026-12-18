#pragma once
#include "Object.h"
#include "Vec2Tween.h"

class Texture;
class RhythmObj : public Object
{
public:
    ~RhythmObj() override;

    Vec2 GetRotatedCacheSize() const;
    void StartSizeTween(Vec2 targetSize, float duration,Vec2Tween::EaseFunction easing = Ease::InOutCubic);
    void Update() override;
    void Render(HDC hdc) override;
    void StartRhythm(Vec2 baseSize);
public:
    void SetTexture(const Texture* tex)
    {
        m_tex = tex;
    }
private:
    void InitRotationCache(HDC refDC);
    void ReleaseRotationCache();
private:
    static constexpr float BEAT_INTERVAL = 60.f / 120.f;
    static constexpr float GROW_DURATION = 0.08f;
    static constexpr float RETURN_DURATION = 0.22f;
    static constexpr float POP_SCALE = 0.85f;

    Vec2 m_baseSize = {};
    bool m_rhythmPlaying = false;
    bool m_isGrowing = false;

    const Texture* m_tex = nullptr;
    Vec2Tween m_sizeTween;
    float m_elapsed = 0.f;


    HDC m_hRotationCacheDC = nullptr;
    HBITMAP m_hRotationCacheBitmap = nullptr;
    HBITMAP m_hOldRotationCacheBitmap = nullptr;
    Vec2 m_rotationCacheSize = {};
};

