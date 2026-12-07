#include "pch.h"
#include "TitlePack.h"

TitlePack::TitlePack()
{
	const Vec2 frameSize = { 132.f, 186.f };
	SetSize(frameSize * 0.75f);
	SetRunAnimation(L"TitlePackRun", {}, frameSize,
		{ frameSize.x, 0.f }, 12, 1.f / 12.f);
}
