#pragma once
#include <Windows.h>

class WindowShake
{
public:
	void Play(HWND window, float duration, float amplitude);
	void Update(float dt);
	void Stop();
	void SetContinuous(HWND window, float amplitude);
private:
	HWND m_window = nullptr;
	POINT m_basePosition = {};
	POINT m_lastPosition = {};

	float m_elapsed = 0.f;
	float m_duration = 0.f;
	float m_amplitude = 0.f;
};