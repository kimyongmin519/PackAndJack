#include "pch.h"
#include "TitleJack.h"

TitleJack::TitleJack()
{
	const Vec2 frameSize = { 132.f, 186.f };
	SetSize(frameSize * 0.75f);
	SetRunAnimation(L"TitleJackRun", {}, frameSize,
		{ frameSize.x, 0.f }, 12, 1.f / 12.f);
}
