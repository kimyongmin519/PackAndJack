#include "pch.h"
#include "TitleRunner.h"
#include "Animator.h"

TitleRunner::TitleRunner()
{
	m_animator = AddComponent<Animator>();
	SetSize({ 96.f, 128.f });
}

void TitleRunner::Update()
{
	Translate({ m_moveSpeed * Time::GetUnscaledDT(), 0.f });
}

bool TitleRunner::SetRunAnimation(const wstring& textureKey,
	Vec2 firstFrame, Vec2 frameSize, Vec2 frameStep,
	int frameCount, float frameTime)
{
	if (textureKey.empty() || frameSize.x <= 0.f ||
		frameSize.y <= 0.f || frameCount <= 0 || frameTime <= 0.f)
		return false;

	if (m_animator->AddAnimation(L"Run", textureKey, firstFrame,
		frameSize, frameStep, frameCount, frameTime, true) == nullptr)
		return false;

	m_animator->SetFlipX(false);
	m_animator->Play(L"Run");
	return true;
}
