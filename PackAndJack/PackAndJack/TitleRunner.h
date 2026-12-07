#pragma once
#include "Object.h"

constexpr float INTRO_DURATION = 2.5f;
constexpr float RUN_HEIGHT_RATIO = 0.72f;
constexpr float RUNNER_GAP = 80.f;
constexpr float OFFSCREEN_MARGIN = -275.f;
constexpr float RUN_SPEED = 125.f;

class Animator;

// Shared movement and animation setup for title-only actors.
class TitleRunner : public Object
{
public:
	TitleRunner();
	void Update() override;

	void SetMoveSpeed(float speed)
	{
		m_moveSpeed = speed;
	}
	bool SetRunAnimation(const wstring& textureKey, Vec2 firstFrame,
		Vec2 frameSize, Vec2 frameStep, int frameCount, float frameTime);

private:
	Animator* m_animator = nullptr;
	float m_moveSpeed = 0.f;
};
