#pragma once
#include <algorithm>

namespace Ease
{
    inline float Linear(float t)
    {
        return std::clamp(t, 0.f, 1.f);
    }

    inline float InCubic(float t)
    {
        t = std::clamp(t, 0.f, 1.f);

        return t * t * t;
    }

    inline float OutCubic(float t)
    {
        t = std::clamp(t, 0.f, 1.f);

        const float remaining = 1.f - t;

        return 1.f - remaining * remaining * remaining;
    }

    inline float InOutCubic(float t)
    {
        t = std::clamp(t, 0.f, 1.f);

        if (t < 0.5f)
            return 4.f * t * t * t;

        const float remaining = 1.f - t;

        return 1.f - 4.f * remaining * remaining * remaining;
    }
}