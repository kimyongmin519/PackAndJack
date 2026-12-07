#pragma once
class ViewSwitchNoise
{
public:
	ViewSwitchNoise() = default;
	~ViewSwitchNoise();

	ViewSwitchNoise(const ViewSwitchNoise&) = delete;
	ViewSwitchNoise& operator=(const ViewSwitchNoise&) = delete;

	bool Init(HDC refDc);
	void Release();

	void Play();
	void Update(float dt);
	void Render(HDC hdc, const RECT& area) const;

	bool IsPlaying() const
	{
		return m_remainingTime > 0.f;
	}

private:
	void GenerateNoise();

	static constexpr int NOISE_WIDTH = 160;
	static constexpr int NOISE_HEIGHT = 90;

	static constexpr float DURATION = 0.2f;
	static constexpr float FRAME_INTERVAL = 1.f / 30.f;

	HDC m_noiseDC = nullptr;
	HBITMAP m_noiseBitmap = nullptr;
	HBITMAP m_oldBitmap = nullptr;

	DWORD* m_pixels = nullptr;

	float m_remainingTime = 0.f;
	float m_frameElapsed = 0.f;

	DWORD m_randomState = 123456789u;
};

